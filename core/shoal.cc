#include "core/shoal.h"

#include <cmath>
#include <cstring>

#include "core/params.h"

namespace xxl {

const char* const kShoalChords[kNumShoalChords] = { "OCTAVES", "FIFTHS", "OPEN", "MINOR 9", "MAJOR 9" };
static const float kPerch[kNumShoalChords][5] = { { 0, 0, 0, 0, 0 }, { 0, 7, 7, 7, 7 }, { 0, 2, 7, 7, 7 }, { 0, 2, 3, 7, 10 }, { 0, 2, 4, 7, 11 } };      // half steps, in every octave

// What a mode of the basin looks like, once for everybody.
static struct Shapes {
  float at[20][65], log2[4 * XXL_SHOAL_GROUPS];
  Shapes() { for (int m = 0; m < 20; ++m) for (int g = 0; g < 65; ++g) at[m][g] = cosf(3.14159265f * (m + 1) * g / 64); for (int k = 0; k < 4 * XXL_SHOAL_GROUPS; ++k) log2[k] = log2f(float(k + 1)); }
} const kShape;

static inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float Sum(const float* x) { float s = 0; for (int i = 0; i < XXL_SHOAL_PARTS; ++i) s += x[i]; return s; }
static inline float Octaves(float note) { return (note - 69.0f) * (1.0f / 12) + 8.7813597f; }      // log2 of Hz
static inline float Cut(float v, float note) { const float low = Octaves(48 + .5f * (note - 48)) - .5f; return low + v * (15.3f - low); }      // follows the keys by half, and is out of the way at 1 for all of them
float ShoalHz(float v, float note) { return exp2f(Cut(v, note)); }

Shoal::V Shoal::Exp2(V x) {
  x = x < -60.0f ? V{ -60.0f, -60.0f, -60.0f, -60.0f } : x;
  const I i = __builtin_convertvector(x + 1000.0f, I) - 1000;
  V f = x - __builtin_convertvector(i, V);
  f = 1.0f + f * (.6931472f + f * (.2401597f + f * (.0558179f + f * (.0089893f + f * .0018775f))));
  return (V)((I)f + i * (1 << 23));
}

void Shoal::Init(uint32_t seed) {
  memset(static_cast<void*>(this), 0, sizeof(*this));
  seed_ = seed; chord_ = -1; level_ = 1; clear_ = true;
  for (int k = 0; k < 4 * kGroups; ++k) {
    Group& g = group_[k / 4];
    g.home[k & 3] = kShape.log2[k];
    g.when[k & 3] = .25f + .25f * Noise() + (.5f / 9) * kShape.log2[k];      // the high ones leave later
  }
}

void Shoal::Chord(int chord) {
  for (int k = 0; k < 4 * kGroups; ++k) {
    const float y = 12 * kShape.log2[k]; const int oct = int(y * (1.0f / 12));
    float best = 99, at = 0;
    for (int o = oct - 1; o <= oct + 1; ++o) for (float q : kPerch[chord]) { const float d = fabsf(12 * o + q - y); if (d < best) { best = d; at = 12 * o + q; } }
    group_[k / 4].perch[k & 3] = k ? at * (1.0f / 12) : 0;      // the lowest stays where it is
  }
  chord_ = chord;
}

// As in deep water, long waves run faster than short ones, so a splash spreads out into ripples. The ends of the basin reflect.
void Shoal::Water(const ShoalKnobs& k) {
  const float tick = kParts * .25f, speed = .5f * exp2f(3.0f * k.flow) * tick, loss = .00035f * speed;      // tick: in ms
  for (int m = 0; m < kModes; ++m) {
    const float w = .0063f * speed * sqrtf(float(m + 1));
    if (m < 7 && ((tick_ / kParts + m * 37) & (1024 / kParts - 1)) == 0) speed_[m] += .15f * Noise() / (1 + .3f * m);      // a little wind, so that it never stands still
    place_[m] += w * speed_[m];
    speed_[m] = (speed_[m] - w * place_[m]) * (1 - loss * (1 + .35f * m));
  }
  memset(height_, 0, sizeof(height_));
  for (int m = 0; m < kModes; ++m) { const float a = 2.2f * place_[m]; const float* q = kShape.at[m]; for (int i = 0; i < kGrid; ++i) height_[i] += a * q[i]; }
  for (float& h : height_) { h = h / (1 + .55f * fabsf(h)); h *= k.water * (h > 0 ? 11.0f : 38.0f); }      // dB
}

// Four sines look at the knobs, and go there in the next 48 samples.
void Shoal::Look(int n, const ShoalKnobs& k, float centre, float cut) {
  Group& g = group_[n];
  // Far above the low pass or the end of hearing, and silent: nothing to do. No sine moves by more than half an octave.
  const float far = centre + g.home[0] - .6f;
  if (!live_[n] && !clear_ && (far > 14.5f || far > cut + 2.2f)) return;
  const bool fresh = clear_ || !live_[n];
  const V zero = { 0, 0, 0, 0 }, one = zero + 1.0f;
  if (((tick_ / kParts + n) & (256 / kParts - 1)) == 0 || clear_) for (int j = 0; j < 4; ++j) { g.sway_to[j] = Noise(); g.glow_to[j] = Noise(); }
  const float slow = .005f * kParts; g.sway += slow * (g.sway_to - g.sway); g.glow += slow * (g.glow_to - g.glow);
  g.at = clear_ ? g.perch : g.at + .0025f * kParts * (g.perch - g.at);
  V a = 2.0f * gathered_ - g.when; a = a < 0.0f ? zero : a > 1.0f ? one : a; a = a * a * (3.0f - 2.0f * a);
  const V x = g.home + a * (g.at - g.home), l = centre + x + .0075f * (.25f + gathered_) * g.sway;
  V db = -6.0206f * g.home + 2.25f * g.glow;
  const V d = l - cut;
  // 48 dB per octave with a round knee, and a broad swell of 3 dB just below it: no edge, and no single sine that sticks out.
  const V u = d * d + .04f; V root; for (int j = 0; j < 4; ++j) root[j] = sqrtf(u[j]);
  db -= 24.0f * (d + root);
  const V f = d + .15f, bell = 1.0f / (1.0f + 6.0f * f * f);
  db += 3.0f * bell * bell;
  if (k.water > 0) for (int j = 0; j < 4; ++j) {
    const float at = Clamp(x[j] * (64.0f / 9), 0, 63.999f); const int i = int(at);
    const float h = height_[i] + (at - i) * (height_[i + 1] - height_[i]);
    db[j] += x[j] < 2 ? (.35f + .325f * x[j]) * h : h;
  }
  // The filters of the multiplier and the analog filter behind it take 3 dB at 16 kHz. Here it costs nothing to give that back.
  const V air = l - 13.4f; db += air > 0.0f ? 10.0f * air * air : zero;
  // The end of hearing, without an edge: 2 dB at 17 kHz, 13 at 18, 58 at 20. Above 22 nothing is left.
  const V over = l - 14.0f; db -= over > 0.0f ? 700.0f * over * over : zero;
  V to = .36f * Exp2(.1660964f * db);
  to = db < -96.0f ? zero : to;
  const V q = to * to; sum_[n & (kParts - 1)] += q[0] + q[1] + q[2] + q[3];
  to *= level_;
  V w = Exp2(l) * (3.14159265f / 48000); w = w > 1.35f ? zero + 1.35f : w;
  const V w2 = w * w, e = 2.0f * w * (1.0f - w2 * (.16666667f - w2 * (.00833333f - w2 * (.000198413f - w2 * .0000027557f))));
  if (fresh) { g.s = zero; g.amp = zero; g.e = e; const V h = 1.0f - .25f * e * e; V c = .5f + .5f * h; for (int i = 0; i < 4; ++i) c = .5f * (c + h / c); g.c = c; }
  else {      // what a sine runs on is an ellipse that depends on its pitch: stay on it
    const V r = (g.s * g.s + g.c * g.c + g.e_to * g.s * g.c) / (1.0f - .25f * g.e_to * g.e_to); V fix = 1.5f - .5f * r; fix = fix < .6f ? zero + .6f : fix;
    g.s *= fix; g.c *= fix; g.amp = g.to; g.e = g.e_to;
  }
  const float part = 1.0f / (kParts * kBlock);
  g.turn = (e - g.e) * part; g.e_to = e; g.step = (to - g.amp) * part; g.to = to;
  live_[n] = g.amp[0] + g.amp[1] + g.amp[2] + g.amp[3] + to[0] + to[1] + to[2] + to[3] > 0;
}

void Shoal::Process(const ShoalKnobs& k, float* out) {
  if (chord_ != ShoalChord(k.chord)) Chord(ShoalChord(k.chord));
  // It never gathers fast, and starts from the note itself each time: short notes stay what they are. Low ones take longest.
  if (k.strike || clear_) {
    gathered_ = 0;
    const float place = .35f + .15f * Noise(), size = .54f * k.velocity;
    for (int m = 0; m < kModes; ++m) { const float q = (m + 1) * (1.0f / 9); speed_[m] += size * cosf(3.14159265f * (m + 1) * place) * expf(-q * q); }
  }
  const float seconds = 2.6f + 5.4f * Clamp((60 - k.note) * (1.0f / 24), 0, 1), most = 1 / (seconds * kControlRate);
  gathered_ += Clamp(k.gather - gathered_, -most, most);
  if (k.water > 0 && (clear_ || !(tick_ & (kParts - 1)))) Water(k);
  const float centre = Octaves(k.note), cut = Cut(k.cut, k.note);
  if (clear_) {
    memset(sum_, 0, sizeof(sum_));
    level_ = 1;
    for (int g = 0; g < kGroups; ++g) Look(g, k, centre, cut);
    clear_ = false;
  } else {
    const int part = tick_ & (kParts - 1);
    sum_[part] = 0;
    for (int g = part; g < kGroups; g += kParts) Look(g, k, centre, cut);
  }
  ++tick_;
  // Crests and crowds can add up: not louder than this.
  const float power = Sum(sum_), goal = power > .2f ? sqrtf(.2f / power) : 1.0f;
  level_ += (goal < level_ ? .05f : .005f) * (goal - level_);

#ifdef __SSE2__
  const bool wide = true;
#else
  const bool wide = sizeof(void*) > 4;
#endif
  if (!wide) {      // a small processor: four sines at a time, in its own registers
    for (int t = 0; t < kBlock; ++t) out[t] = 0;
    for (int g = 0; g < kGroups; ++g) if (live_[g]) {
      Group& q = group_[g];
      for (int j = 0; j < 4; j += 2) {
        float s0 = q.s[j], c0 = q.c[j], e0 = q.e[j], a0 = q.amp[j], s1 = q.s[j + 1], c1 = q.c[j + 1], e1 = q.e[j + 1], a1 = q.amp[j + 1];
        const float t0 = q.turn[j], t1 = q.turn[j + 1], d0 = q.step[j], d1 = q.step[j + 1];
        for (int t = 0; t < kBlock; ++t) {
          float o = out[t];
          s0 += e0 * c0; s1 += e1 * c1; a0 += d0; a1 += d1; c0 -= e0 * s0; c1 -= e1 * s1; e0 += t0; e1 += t1;
          o += a0 * s0; o += a1 * s1; out[t] = o;
        }
        q.s[j] = s0; q.c[j] = c0; q.e[j] = e0; q.amp[j] = a0; q.s[j + 1] = s1; q.c[j + 1] = c1; q.e[j + 1] = e1; q.amp[j + 1] = a1;
      }
    }
    return;
  }
  int use[kGroups + 3], n = 0;
  for (int g = 0; g < kGroups; ++g) if (live_[g]) use[n++] = g;
  V sum[kBlock]; memset(sum, 0, sizeof(sum));
  int i = 0;
  for (; i + 3 <= n; i += 3) {      // three groups side by side: each step of one has to wait for the last
    Group &a = group_[use[i]], &b = group_[use[i + 1]], &c = group_[use[i + 2]];
    V s0 = a.s, c0 = a.c, a0 = a.amp, s1 = b.s, c1 = b.c, a1 = b.amp, s2 = c.s, c2 = c.c, a2 = c.amp;
    V e0 = a.e, e1 = b.e, e2 = c.e; const V t0 = a.turn, t1 = b.turn, t2 = c.turn, d0 = a.step, d1 = b.step, d2 = c.step;
    for (int t = 0; t < kBlock; ++t) {
      s0 += e0 * c0; s1 += e1 * c1; s2 += e2 * c2;
      c0 -= e0 * s0; c1 -= e1 * s1; c2 -= e2 * s2;
      a0 += d0; a1 += d1; a2 += d2;
      e0 += t0; e1 += t1; e2 += t2;
      sum[t] += a0 * s0 + a1 * s1 + a2 * s2;
    }
    a.e = e0; b.e = e1; c.e = e2;
    a.s = s0; a.c = c0; a.amp = a0; b.s = s1; b.c = c1; b.amp = a1; c.s = s2; c.c = c2; c.amp = a2;
  }
  for (; i < n; ++i) {
    Group& a = group_[use[i]];
    V s = a.s, c = a.c, m = a.amp, e = a.e; const V d = a.step, r = a.turn;
    for (int t = 0; t < kBlock; ++t) { s += e * c; c -= e * s; m += d; e += r; sum[t] += m * s; }
    a.e = e; a.s = s; a.c = c; a.amp = m;
  }
  for (int t = 0; t < kBlock; ++t) out[t] = sum[t][0] + sum[t][1] + sum[t][2] + sum[t][3];
}

}  // namespace xxl
