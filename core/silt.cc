#include "core/silt.h"

#include "core/between.h"
#include "core/space_parts.h"

namespace xxl {

namespace silt {
const float kOwn = 7636 / kFs;                       // how long the sound stays in the blur of the round: the lengths of its loops together
static float Tape(const float* p) { const float s = Clip(p[FX_SIZE], 0, 1); return s < .7f ? .56f * exp2f(-3 * (1 - s / .7f)) : .56f + .7f * (s - .7f) / .3f; }
float Beat(const float* p) { return Tape(p) + kOwn; }
// The round alone, without its filters. 22.7 s as chosen: 1.9 dB a round.
static float Lasts(const float* p) { const float r = Clip(p[FX_REVERB], 0, 1); return 60 * (.56f + kOwn) / 1.9f * (r < .4f ? powf(20, r / .4f - 1) : powf(10, (r - .4f) / .6f)); }
static float Top(const float* p) { const float own = 1 - expf(-2 * kPi * 2600 / kFs), b = Bright(p); return b < 0 ? own * exp2f(3 * b) : own + (1 - own) * b; }
float DecaySeconds(const float* p) {
  const float c = cosf(2 * kPi * 400 / kFs), k = Top(p), beat = Beat(p); float loss = .13f;   // .13 dB: the high-pass
  for (const float a : { k, std::max(.55f, k) }) loss += 10 * log10f((1 - 2 * (1 - a) * c + (1 - a) * (1 - a)) / (a * a));
  return 60 * beat / (60 * beat / Lasts(p) + loss);
}
float Blur(const float* p) { return Clip(p[FX_DENSITY], 0, 1) / .85f; }
float Cloud(const float* p) { return Clip(p[FX_SHAPE], 0, 1); }
float PreDelay(const float* p) { const float t = Clip((p[FX_TIME] - .05f) / .95f, 0, 1); return .5f * t * t; }
float Bright(const float* p) { const float f = Clip(p[FX_FEEDBACK], 0, 1); return f < .2f ? f / .2f - 1 : (f - .2f) / .8f; }
float Tone(const float* p) { return 12 * Clip(p[FX_SIZE_RND], -1, 1); }
float Width(const float* p) { return 1 + Clip(p[FX_SHAPE_RND], -1, 1); }
float Sway(const float* p) { const float m = Clip(p[FX_PITCH_RND], -1, 1); return m < 0 ? 1 + m : 1 + 5 * m; }
}  // namespace silt

namespace {
const int kLoop = 65536;                             // 1.36 s
// Loops of the blur in the round, and of the haze that is only heard: primes, and never the same on both sides.
const int kBlur[2][4] = { { 887, 1361, 2111, 3187 }, { 941, 1409, 2017, 3359 } }, kHaze[2][4] = { { 1423, 2687, 4649, 7573 }, { 1597, 2503, 4987, 7219 } };
inline float Soft(float x) { const float a = fabsf(x); return a < .6f ? x : (x < 0 ? -1 : 1) * (.6f + .6f * (1 - 1 / (1 + (a - .6f) / .6f))); }
struct Half { Line<kLoop> tape; Line<32768> pre; Line<8192> blur[4]; Line<16384> haze[4]; Length wait; Shelf tilt; float low[2], high; Drift wow, slow; float at; };
}  // namespace

struct Silt::State {
  Half side[2]; Between table;
  uint32_t w, age; float turn;
  float round, top, blur, haze, cloud, width, dry, wet, hold, tone; bool fresh, seed; int leaving, entering;
};

Silt::Silt() : s_(static_cast<State*>(calloc(1, sizeof(State)))) { if (!s_) abort(); s_->table.Init(); Reset(); }
Silt::~Silt() { free(s_); }

static void Forget(Silt::State& s) { s.age = 0; for (Half& q : s.side) { q.low[0] = q.low[1] = q.high = q.tilt.z = 0; } }

void Silt::Reset() {
  State& s = *s_; Forget(s); s.turn = 0; s.fresh = true; s.seed = false; s.leaving = s.entering = 0; s.tone = 99; s.hold = 0;
  for (int k = 0; k < 2; ++k) { s.side[k].wow.Init(991 * (k + 3), .37f); s.side[k].slow.Init(7717 * (k + 5), .09f); }
}

void Silt::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *s_; const float one = 1.0f / size;
  // ---- what the knobs ask for ----
  const float beat = silt::Tape(p), lasts = silt::Lasts(p), tone = silt::Tone(p), hold = p[FX_FREEZE] > .5f ? 1 : 0;
  const float round = powf(10, std::max(-60.0f, -60 * silt::Beat(p) / lasts) / 20), b = silt::Blur(p), blur = b < 1 ? .46f * b : .46f + .2f * (b - 1) / (1 / .85f - 1);
  const float top = silt::Top(p), haze = std::min(.62f, powf(10, -3 * .158f / lasts));   // the haze never rings longer than the repeats
  const float mix = Clip(p[FX_DRYWET], 0, 1) * .5f * kPi, dry = cosf(mix), wet = sinf(mix), cloud = silt::Cloud(p), width = silt::Width(p), low_k = 1 - expf(-2 * kPi * 70 / kFs);
  if (tone != s.tone) { s.tone = tone; for (Half& q : s.side) q.tilt.Set(900, tone, true); }
  // Clean repeats come evenly: the first one waits for what the blur adds to the others.
  const float wait = std::max(1, int((silt::PreDelay(p) + silt::kOwn * std::max(0.0f, 1 - b)) * kFs)), sway = .0024f * silt::Sway(p) * (1 - hold), flutter = .00005f * std::min(4.0f, silt::Sway(p)) * (1 - hold) * kFs;
  if (s.fresh) {
    s.fresh = false; s.round = round; s.top = top; s.blur = blur; s.haze = haze; s.cloud = cloud; s.width = width; s.dry = dry; s.wet = wet;
    for (Half& q : s.side) { q.at = beat * kFs; q.wait.goal = wait; q.wait.Start(); }
  }
  float step[2];
  for (int k = 0; k < 2; ++k) {
    Half& q = s.side[k]; q.wait.goal = wait; q.wait.Block(0, one);
    // A turned SIZE is a tape whose speed changes: no faster than a fifth up or down. While FREEZE holds, whole samples: then nothing is lost.
    float goal = (beat + sway * (q.slow.Next() * 1.6f + .6f * q.wow.Next())) * kFs; if (hold) goal = roundf(goal);
    step[k] = Clip(goal - q.at, -5, 5) * one;
  }
  s.round += .05f * (round - s.round); s.top += .05f * (top - s.top); s.blur += .02f * (blur - s.blur); s.haze += .02f * (haze - s.haze);
  // A part stays on its side. What is the same on both sides gains by that, up to 1 + stay: so less stays when the round
  // itself loses little. (1 + stay) * round is then always under 1, and no setting can build up by itself.
  const float stay = Clip(.62f * (1 / std::max(.01f, s.round) - 1), 0, .15f), cross = stay == .15f ? .9887f : sqrtf(1 - stay * stay);
  const float d_cloud = (cloud - s.cloud) * one, d_width = (width - s.width) * one, d_dry = (dry - s.dry) * one, d_wet = (wet - s.wet) * one, d_hold = Clip(hold - s.hold, -.025f, .025f) * one;
  const bool seed = p[FX_SEED] > .5f || played > 0;
  if (seed && !s.seed && !s.leaving) s.leaving = 240;
  s.seed = seed;

  for (int i = 0; i < size; ++i) {
    --s.w; if (s.age < 1u << 20) ++s.age;
    s.cloud += d_cloud; s.width += d_width; s.dry += d_dry; s.wet += d_wet; s.hold += d_hold;
    float gate = 1; if (s.leaving) gate = s.leaving / 240.0f; else if (s.entering) gate = 1 - s.entering / 240.0f;
    s.turn += 5.3f / kFs; if (s.turn > 1) s.turn -= 1;
    const float f = sinf(2 * kPi * s.turn) * flutter, free = 1 - s.hold; float y[2], in[2], out[2];
    for (int k = 0; k < 2; ++k) {
      Half& q = s.side[k]; q.at += step[k]; const float d = std::max(64.0f, q.at + (k ? f : -f)); const uint32_t whole = uint32_t(d);
      y[k] = whole + 20 < s.age ? s.table.Read(q.tape.b, s.w + whole, kLoop - 1, d - whole) : 0;
      float x = q.tilt.Process((k ? r : l)[i] * (s.leaving ? 1 : gate)); q.pre.Push(s.w, x);
      if (q.wait.still) x = int(q.wait.now) > 1 ? q.pre.At(s.w, s.age, int(q.wait.now)) : x; else { q.wait.now += q.wait.step; x = q.pre.Between(s.w, s.age, std::max(1.0f, q.wait.now)); }
      in[k] = x * free;
    }
    for (int k = 0; k < 2; ++k) {
      Half& q = s.side[k]; float v = stay * y[k] + cross * y[1 - k];        // from side to side
      if (s.hold > 0) v += s.hold * (y[1 - k] - v);
      const float held = v;
      for (int j = 0; j < 4; ++j) { const float d = q.blur[j].At(s.w + 1, s.age - 1, kBlur[k][j]), a = v - s.blur * d; q.blur[j].Push(s.w, a); v = d + s.blur * a; }
      q.low[0] += s.top * (v - q.low[0]); q.low[1] += std::max(.55f, s.top) * (q.low[0] - q.low[1]); q.high += low_k * (q.low[1] - q.high); v = s.round * (q.low[1] - q.high);
      const float feed = k ? .35f * (.5f * in[0] + .9f * in[1]) : .74f * in[0] + .2f * in[1];
      q.tape.Push(s.w, s.hold >= 1 ? held : Soft(v + s.hold * (held - v) + feed));
      // What is heard is half the repeat itself, half a soft cloud around it.
      float c = y[k]; for (int j = 0; j < 4; ++j) { const float d = q.haze[j].At(s.w + 1, s.age - 1, kHaze[k][j]), a = c - s.haze * d; q.haze[j].Push(s.w, a); c = d + s.haze * a; }
      out[k] = (k ? 1.045f : .836f) * ((1 - s.cloud) * y[k] + s.cloud * 1.3f * c);
    }
    const float left = out[0] + .096f * out[1], right = out[1] + .15f * out[0], middle = .5f * (left + right), beside = .5f * s.width * (left - right);
    l[i] = s.dry * l[i] + s.wet * gate * (middle + beside); r[i] = s.dry * r[i] + s.wet * gate * (middle - beside);
    if (s.leaving) { if (!--s.leaving) { Forget(s); s.entering = 240; } } else if (s.entering) --s.entering;
  }
}

}  // namespace xxl
