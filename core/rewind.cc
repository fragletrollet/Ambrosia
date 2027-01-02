#include "core/rewind.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

namespace xxl {

static const float kFs = 48000.0f, kPi = 3.14159265f;
static inline float Db(float d) { return powf(10.0f, d * .05f); }
static inline float Clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

// ---- the knobs ----
namespace rewind {
static const float kWindow[2] = { 1.0f, 2.5f };      // how far back a piece reaches, seconds
static const float kCents[2] = { 21, -15 };
static const float kSeam = .016f;
static float Width(const float* p) { const float w = Clip(p[FX_PITCH_RND], -1, 1); return w < 0 ? 1 + w : 1 + 3 * w; }
float DetuneCents(const float* p) { return (kCents[0] - kCents[1]) * Width(p); }
static float Ratio(const float* p, int v) {
  return exp2f(roundf(Clip(p[FX_PITCH], -24, 24)) / 12 + kCents[v] * Width(p) / 1200);
}
static float Window(const float* p, int v) {
  const float s = Clip(p[FX_SIZE], 0, 1);
  return kWindow[v] * exp2f(s < .7f ? -4 * (1 - s / .7f) : 2 * (s - .7f) / .3f);
}
// While a piece runs back the newest moment runs away from it, so it lasts shorter than it reaches.
static float Piece(const float* p, int v, float ratio) { return Window(p, v) / (1 + ratio); }
static float Edge(const float* p, float piece) {
  const float s = Clip(p[FX_SHAPE], 0, 1), most = .5f * piece;
  const float e = s <= .5f ? .001f * powf(16, 2 * s) : kSeam * powf(std::max(1.0f, most / kSeam), 2 * s - 1);
  return std::min(e, most);
}
float PieceSeconds(const float* p, int v) { return Piece(p, v, Ratio(p, v)); }
float EdgeSeconds(const float* p, int v) { return Edge(p, PieceSeconds(p, v)); }
float LagSeconds(const float* p) { const float t = Clip((p[FX_TIME] - .05f) / .95f, 0, 1); return 6 * t * t; }
float DecaySeconds(const float* p) { const float r = Clip(p[FX_REVERB], 0, 1); return r < .4f ? .5f * powf(50, r / .4f) : 25 * powf(8, (r - .4f) / .6f); }
float Bright(const float* p) { const float f = Clip(p[FX_FEEDBACK], 0, 1); return f < .2f ? f / .2f - 1 : (f - .2f) / .8f; }
void Balance(const float* p, float* back, float* forward) {
  const float d = Clip(p[FX_DENSITY], 0, 1), under = .631f;      // -4 dB
  *back = d < .85f ? d / .85f : 1;
  *forward = d < .85f ? 1 + (under - 1) * d / .85f : under * (1 - d) / .15f;
}
}  // namespace rewind

// ---- parts ----
// Reading between two samples with a windowed sinc. The original draws a straight line, which costs treble on every round of
// the reverb. That is a part of its sound, so both are here.
namespace {
const int kTaps = 16, kPhases = 128;
struct Between {
  float c[kPhases + 1][kTaps];
  static float Bessel(float x) { float s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0f * k * k); s += t; } return s; }
  void Init() {
    for (int p = 0; p <= kPhases; ++p) {
      float sum = 0;
      for (int i = 0; i < kTaps; ++i) {
        const float x = i - (kTaps / 2 - 1) - float(p) / kPhases, u = x / (kTaps / 2), w = u * u < 1 ? Bessel(7 * sqrtf(1 - u * u)) : 0;
        sum += c[p][i] = w * (fabsf(x) < 1e-6f ? 1 : sinf(kPi * x) / (kPi * x));
      }
      for (int i = 0; i < kTaps; ++i) c[p][i] /= sum;
    }
  }
  // Higher places are older.
  float Read(const float* b, uint32_t i, uint32_t mask, float f) const {
    const float q = f * kPhases; const int p = std::min(kPhases - 1, int(q)); const float m = q - p;
    const float* u = c[p]; const float* v = c[p + 1];
    const uint32_t first = (i - (kTaps / 2 - 1)) & mask; float y = 0;
    if (first + kTaps <= mask + 1) for (int k = 0; k < kTaps; ++k) y += b[first + k] * (u[k] + m * (v[k] - u[k]));
    else for (int k = 0; k < kTaps; ++k) y += b[(first + k) & mask] * (u[k] + m * (v[k] - u[k]));
    return y;
  }
};

struct Biquad {
  float b0, b1, b2, a1, a2, z1, z2;
  void Set(float x0, float x1, float x2, float y0, float y1, float y2) { b0 = x0 / y0; b1 = x1 / y0; b2 = x2 / y0; a1 = y1 / y0; a2 = y2 / y0; z1 = z2 = 0; }
  void Mid(float f, float db, float q) {
    const float a = powf(10, db / 40), w = 2 * kPi * f / kFs, s = sinf(w) / (2 * q), c = cosf(w);
    Set(1 + s * a, -2 * c, 1 - s * a, 1 + s / a, -2 * c, 1 - s / a);
  }
  void Shelf(float f, float db, bool high) {         // 6 dB per octave, half of the decibels at f
    const float t = tanf(kPi * f / kFs), g = powf(10, db / 40);
    if (high) Set(g * g + g * t, g * t - g * g, 0, 1 + g * t, g * t - 1, 0); else Set(1 + g * t, g * t - 1, 0, 1 + t / g, t / g - 1, 0);
  }
  float Process(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

struct Drift {                                       // slow random movement between -1 and 1
  uint32_t seed; float from, to, at, step;
  void Init(uint32_t s, float hz) { seed = s; from = to = 0; at = 1; step = hz * 2 * 12 / kFs; }
  float Next() {
    at += step;
    if (at >= 1) { at -= 1; if (at > 1) at = 0; from = to; seed = seed * 1664525u + 1013904223u; to = float(int32_t(seed)) / 2147483648.0f; }
    return from + (to - from) * at * at * (3 - 2 * at);
  }
};

// Eight delay lines that feed each other through a reflection: each gets a quarter of the sum, minus itself. Left goes into
// lines 1 3 5 7, right into 2 4 6 8. What enters line 3 is the left output, line 4 the right one. No diffusers: the grain is wanted.
const float kLine[8] = { .100f, .089f, .058f, .1021f, .0895f, .097f, .101f, .103f };
const uint32_t kLineMask = 8191, kPreMask = 4095;
struct Reverb {
  float line[8][kLineMask + 1], pre[2][kPreMask + 1];
  Drift drift[8]; float now[8], low[8], gain[8], k, high, decay, bright; uint32_t w;
  void Reset() {
    memset(line, 0, sizeof(line)); memset(pre, 0, sizeof(pre)); w = 0; decay = -1; bright = 0;
    for (int i = 0; i < 8; ++i) { drift[i].Init(7919 * (i + 1), 2 * (.55f + .13f * i)); now[i] = (kLine[i] + .00025f) * kFs - 1; low[i] = 0; }
    k = 1 - expf(-2 * kPi * 8000 / kFs); high = Db(-.5f);
  }
  void Process(const Between& table, float seconds, float b, const float* l, const float* r, float* ol, float* od, int size) {
    if (seconds != decay) { decay = seconds; for (int i = 0; i < 8; ++i) gain[i] = powf(10, -3 * kLine[i] / seconds); }
    if (b != bright) { bright = b; high = Db(b < 0 ? -.5f + 2.5f * b : -.5f * (1 - b)); }
    float step[8];
    for (int i = 0; i < 8; ++i) step[i] = ((kLine[i] + .00025f + .0001f * drift[i].Next()) * kFs - 1 - now[i]) / size;
    for (int n = 0; n < size; ++n) {
      --w;
      pre[0][w & kPreMask] = l[n]; pre[1][w & kPreMask] = r[n];
      const float x[2] = { pre[0][(w + 2400) & kPreMask], pre[1][(w + 2400) & kPreMask] };
      float a[8], sum = 0;
      for (int i = 0; i < 8; ++i) {
        now[i] += step[i];
        const int d = int(now[i]); const float f = now[i] - d; const uint32_t at = w + 1 + d;
        const float y0 = line[i][at & kLineMask]; float y = y0 + f * (line[i][(at + 1) & kLineMask] - y0);
        if (bright > 0) y += bright * (table.Read(line[i], at, kLineMask, f) - y);
        low[i] += k * (y - low[i]); sum += a[i] = gain[i] * (low[i] + high * (y - low[i]));
      }
      sum *= .25f;
      for (int i = 0; i < 8; ++i) line[i][w & kLineMask] = a[i] = sum - a[i] + x[i & 1];
      ol[n] = a[2]; od[n] = a[3];
    }
  }
};

const uint32_t kTape = 1 << 20, kTapeMask = kTape - 1;      // 21 seconds of one side. Written downwards: higher places are older

// One voice. A piece is a head that runs back over the tape. The next one starts before the last has faded.
struct Voice {
  struct Head { uint32_t at; float between, level, step; bool on; } head[4];
  float ran; bool started;
  void Reset() { memset(head, 0, sizeof(head)); ran = 1; started = false; }
  void Next(uint32_t now, float lag, float ratio, float fade) {
    Head* h = head;
    for (Head& q : head) { q.step = -1 / fade; if (!q.on) h = &q; else if (h->on && q.level < h->level) h = &q; }
    h->on = true; h->at = now + uint32_t(std::max(8.0f, lag - .5f * std::min(fade, rewind::kSeam * kFs) * (1 + ratio)));
    h->between = 0; h->level = started ? 0 : 1; h->step = 1 / fade; started = true; ran = 0;
  }
};
}  // namespace

struct Rewind::State {
  Between table; Biquad eq[2][5]; Reverb reverb; Voice voice[2];
  uint32_t now, filled; float record; bool seed, fresh;
  float dry, wet, back, forward;
  float tape[2][kTape];
};

Rewind::Rewind() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
  if (!s_) abort();
  s_->table.Init(); Reset();
}
Rewind::~Rewind() { free(s_); }

void Rewind::Reset() {
  State& s = *s_;
  for (int c = 0; c < 2; ++c) {
    s.eq[c][0].Mid(458, 5, 1.3f); s.eq[c][1].Mid(458, 5, 2); s.eq[c][2].Mid(175, 4, .9f);
    s.eq[c][3].Shelf(79.5f, 9, false); s.eq[c][4].Shelf(6016, 8, true);
    s.voice[c].Reset();
  }
  s.reverb.Reset(); s.now = 0; s.filled = 0; s.record = 1; s.seed = false; s.fresh = true;
}

static inline float Round(float x) {                 // straight to 0.8, never above 1.5
  const float a = fabsf(x);
  if (a <= .8f) return x;
  const float y = .8f + .7f * (1 - 1 / (1 + (a - .8f) / .7f));
  return x < 0 ? -y : y;
}

void Rewind::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *s_;
  float x[2][12], y[2][12];
  size = std::min(size, 12);
  float back, forward; rewind::Balance(p, &back, &forward);
  const float mix = Clip(p[FX_DRYWET], 0, 1) * .5f * kPi, dry = cosf(mix), wet = sinf(mix);
  if (s.fresh) { s.fresh = false; s.back = back; s.forward = forward; s.dry = dry; s.wet = wet; }
  const float trim = Db(-7.54f - 12);                // 12 dB under the original: then the factory sounds are about as loud as with GRAINS
  for (int c = 0; c < 2; ++c) {
    const float* in = c ? r : l;
    for (int n = 0; n < size; ++n) { float v = trim * in[n]; for (Biquad& q : s.eq[c]) v = q.Process(v); x[c][n] = v; }
  }
  s.reverb.Process(s.table, rewind::DecaySeconds(p), rewind::Bright(p), x[0], x[1], y[0], y[1], size);

  // SEED starts both voices again, together. FREEZE stops the tape: they go on with the same moment.
  const bool seed = p[FX_SEED] > .5f || played > 0, freeze = p[FX_FREEZE] > .5f, again = seed && !s.seed;
  s.seed = seed;
  float piece[2], ratio[2], fade[2], slow = 0;
  const float lag = (.058f + rewind::LagSeconds(p)) * kFs, bright = std::max(0.0f, rewind::Bright(p));
  for (int v = 0; v < 2; ++v) {
    ratio[v] = rewind::Ratio(p, v);
    const float seconds = rewind::Piece(p, v, ratio[v]);
    piece[v] = 1 / (seconds * kFs); fade[v] = std::max(8.0f, rewind::Edge(p, seconds) * kFs);
    if (again) s.voice[v].Next(s.now, lag, ratio[v], std::min(fade[v], rewind::kSeam * kFs));
  }
  slow = Clip(2 * p[FX_SHAPE] - 1, 0, 1);            // long crossfades keep the loudness, short ones are straight lines
  const float one = 1.0f / size, d_back = (back - s.back) * one, d_forward = (forward - s.forward) * one, d_dry = (dry - s.dry) * one, d_wet = (wet - s.wet) * one;
  for (int n = 0; n < size; ++n) {
    s.record = Clip(s.record + (freeze ? -1.0f : 1.0f) / 480, 0, 1);
    if (s.record > 0) {                              // the edge of a stop fades, so that nobody hears it backwards later
      --s.now; if (s.filled < kTape) ++s.filled;
      for (int c = 0; c < 2; ++c) s.tape[c][s.now & kTapeMask] = y[c][n] * s.record;
    }
    s.back += d_back; s.forward += d_forward; s.dry += d_dry; s.wet += d_wet;
    for (int v = 0; v < 2; ++v) {
      Voice& q = s.voice[v];
      if ((q.ran += piece[v]) >= 1) q.Next(s.now, lag, ratio[v], fade[v]);
      float sum = 0;
      for (Voice::Head& h : q.head) {
        if (!h.on) continue;
        h.level += h.step;
        if (h.level <= 0) { h.on = false; continue; }
        if (h.level >= 1) { h.level = 1; if (h.step > 0) h.step = 0; }
        if (h.at - s.now < s.filled) {
          const float* const tape = s.tape[v];
          const float a = tape[h.at & kTapeMask]; float z = a + h.between * (tape[(h.at + 1) & kTapeMask] - a);
          if (bright > 0) z += bright * (s.table.Read(tape, h.at, kTapeMask, h.between) - z);
          const float u = h.level * h.level, round = h.level * (1.5704f + u * (.0723f * u - .6427f));      // a quarter of a sine
          sum += z * (h.level + slow * (round - h.level));
        }
        h.between += ratio[v]; const int whole = int(h.between); h.between -= whole; h.at += whole;
      }
      float* const out = v ? r : l;
      out[n] = s.dry * out[n] + s.wet * Round(s.forward * y[v][n] - s.back * sum);
    }
  }
}

}  // namespace xxl
