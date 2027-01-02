#include "core/mist.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace xxl {

static const float kFs = 48000.0f, kPi = 3.14159265f;
static inline float Clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

namespace mist {
float DecaySeconds(const float* p) { const float r = Clip(p[FX_REVERB], 0, 1); return r < .4f ? 7 * powf(14, r / .4f - 1) : 7 * powf(12, (r - .4f) / .6f); }
float Jump(const float* p) { const float d = Clip(p[FX_DENSITY], 0, 1); return d < .85f ? .04f + .31f * (d / .85f) * (d / .85f) : .35f + .65f * (d - .85f) / .15f; }
float Spread(const float* p) { const float s = Clip(p[FX_SIZE], 0, 1); return s < .7f ? (s / .7f) * (s / .7f) * (s / .7f) : 1 + 11 * (s - .7f) / .3f; }
float Swell(const float* p) { const float x = 2 * Clip(p[FX_SHAPE], 0, 1) - 1; return x > 0 ? 3 * x * x : 0; }
float Clear(const float* p) { return Clip(1 - 2 * p[FX_SHAPE], 0, 1); }
float PreDelay(const float* p) { const float t = Clip((p[FX_TIME] - .05f) / .95f, 0, 1); return .5f * t * t; }
float Bright(const float* p) { const float f = Clip(p[FX_FEEDBACK], 0, 1); return f < .2f ? f / .2f - 1 : (f - .2f) / .8f; }
float Tone(const float* p) { return 12 * Clip(p[FX_SIZE_RND], -1, 1); }
float Width(const float* p) { return 1 + Clip(p[FX_SHAPE_RND], -1, 1); }
}

namespace {
#ifdef ROOM_TUNE
float kTune[16] = { .10f, .35f, 2600, 1.0f, .25f, .8f, 60, .5f };
#else
const float kTune[16] = { .10f, .35f, 2600, 1.0f, .25f, .8f, 60, .5f };
#endif
// 0 leak per step at 440 Hz, 1 how far the phase jumps (1 = anywhere), 2 above this Hz it fades faster, 3 by this power, 4 share of the other side, 5 dB, 6 lowest Hz, 7 treble slope of what goes in
const int kBits = 14, kSize = 1 << kBits, kHop = kSize / 4, kHalf = kSize / 2;
}
#ifdef ROOM_TUNE
float* MistFloats() { return kTune; }
#endif

struct Mist::State {
  float window[kSize], sine[kSize / 2 + kSize / 4];        // the window, and a sine with a quarter more, for the cosine
  float in[2][4 * kSize], out[2][2 * kSize];                       // rings
  float re[kSize], im[kSize];                              // the work
  float power[2][kHalf], keep[kHalf], leak[kHalf], phase[2][kHalf], send[kHalf], slow[kHalf], tint[kHalf], tilt[kHalf], rise[2][kHalf];        // slow: how much faster each band fades, tint: how loud it goes in
  uint32_t at, from, dice, since; int stage, cursor, todo, clear; float decay, slower, tone, dry, wet, width, gate; bool fresh, seed;
  int lag; float jump, spread, swell, contrast, ratio, mean[2];     // what the knobs ask of this step
};

Mist::Mist() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
  if (!s_) abort();
  State& s = *s_;
  for (int i = 0; i < kSize; ++i) s.window[i] = .5f - .5f * cosf(2 * kPi * i / kSize);
  for (int i = 0; i < kSize / 2 + kSize / 4; ++i) s.sine[i] = sinf(2 * kPi * i / kSize);
  for (int i = 1; i < kHalf; ++i) {
    const float f = i * kFs / kSize, low = (f / kTune[6]) * (f / kTune[6]);
    s.slow[i] = powf(f / kTune[2], kTune[3] * 2); s.tilt[i] = .33219281f * Clip(log2f(f / 900) / 2, -1, 1); s.leak[i] = std::min(.5f, kTune[0] * (f / 440) * (f / 440));       // as wide everywhere, counted in cents
    s.tint[i] = powf(10, .1f * kTune[5]) * low / (1 + low) / (1 + powf(f / 5000, 2 * kTune[7] + 2));
  }
  s.dice = 1; for (int k = 0; k < 2; ++k) for (float& x : s.phase[k]) { s.dice = s.dice * 1664525u + 1013904223u; x = (s.dice >> 8) / 16777216.0f; }
  Reset();
}
Mist::~Mist() { free(s_); }

// Silence from now on. The memory is emptied bit by bit while nothing is heard, and what came in before counts as silence.
static void Forget(Mist::State& s) { s.stage = 99; s.cursor = 0; s.since = s.at; s.clear = 0; }

void Mist::Reset() { State& s = *s_; Forget(s); s.decay = -1; s.todo = 0; s.gate = 0; s.fresh = true; s.seed = false; }

static inline int Turned(int i) {                    // the bits the other way round
  uint32_t x = i;
  x = (x >> 1 & 0x5555) | (x & 0x5555) << 1; x = (x >> 2 & 0x3333) | (x & 0x3333) << 2; x = (x >> 4 & 0x0f0f) | (x & 0x0f0f) << 4; x = (x >> 8 & 0xff) | (x & 0xff) << 8;
  return x >> (16 - kBits);
}

// Butterflies from..to (of kHalf) of one stage of a transform, forwards (sign 1) or back (-1).
static void Butterflies(Mist::State& s, int stage, int from, int to, float sign) {
  const int half = 1 << stage, step = kHalf >> stage;
  for (int n = from; n < to;) {
    const int j0 = n & (half - 1), a0 = (n >> stage) * 2 * half, end = std::min(to, n - j0 + half);
    for (int j = j0; n < end; ++n, ++j) {
      const int a = a0 + j, b = a + half;
      const float c = s.sine[j * step + kSize / 4], d = -sign * s.sine[j * step];
      const float x = s.re[b] * c - s.im[b] * d, y = s.re[b] * d + s.im[b] * c;
      s.re[b] = s.re[a] - x; s.im[b] = s.im[a] - y; s.re[a] += x; s.im[a] += y;
    }
  }
}

// One step is: 0 fetch, 1-14 transform, 15 the bands, 16 sort, 17-30 transform back, 31 put out. Costs are in butterflies.
static void Work(Mist::State& s, int budget, const float* p) {
  while (budget > 0 && s.stage <= 31) {
    const bool whole = s.stage == 0 || s.stage == 16 || s.stage == 31; const int length = whole ? kSize : kHalf, cost = s.stage == 15 ? 6 : 1;
    const int from = s.cursor, to = std::min(length, from + std::max(1, budget / cost));
    if (s.stage == 0) {
      for (int i = from; i < to; ++i) { const int j = Turned(i); const uint32_t age = kSize - j + s.lag, a = (s.from - age) & (4 * kSize - 1); const float w = age <= s.from - s.since ? s.window[j] : 0; s.re[i] = s.in[0][a] * w; s.im[i] = s.in[1][a] * w; }
    } else if (s.stage < 15) Butterflies(s, s.stage - 1, from, to, 1);
    else if (s.stage == 15) {
      const bool hold = p[FX_FREEZE] > .5f; const float jump = s.jump, other = kTune[4], own = 1 - other, spread = s.spread, rise = s.swell > 0 ? 1 - exp2f(-4.3f * kHop / kFs / s.swell) : 1, c2 = 9 * s.contrast * s.contrast, makeup = 1 + 2 * s.contrast;
      const bool moved = s.ratio != 1, clear = s.contrast > 0; const float same = sqrtf(1 / s.ratio);
      float mean[2] = { s.mean[0], s.mean[1] };
      for (int i = from; i < to; ++i) {
        if (!i) { s.re[0] = s.im[0] = s.re[kHalf] = s.im[kHalf] = 0; continue; }
        // Two real signals in one transform: take them apart.
        const int m = kSize - i;
        const float ar = .5f * (s.re[i] + s.re[m]), ai = .5f * (s.im[i] - s.im[m]), br = .5f * (s.im[i] + s.im[m]), bi = .5f * (s.re[m] - s.re[i]);
        float e[2] = { ar * ar + ai * ai, br * br + bi * bi }, y[2][2];
        for (int k = 0; k < 2; ++k) e[k] = s.rise[k][i] += rise * (e[k] - s.rise[k][i]);
        for (int k = 0; k < 2; ++k) {
          float* q = s.power[k];
          const float below = q[i - 1], above = i + 1 < kHalf ? q[i + 1] : 0;      // the lower neighbour is new already: a little more goes up than down
          q[i] = hold ? q[i] : (q[i] + std::min(.5f, spread * s.leak[i]) * (.5f * (below + above) - q[i])) * s.keep[i] + s.send[i] * (own * e[k] + other * e[k ^ 1]);
          s.dice = s.dice * 1664525u + 1013904223u;
          float f = s.phase[k][i] + .25f * (i & 3) + jump * (float(s.dice >> 8) / 16777216.0f - .5f); f -= floorf(f); s.phase[k][i] = f;
          float from = q[i];
          if (moved) { const float x = i / s.ratio; const int n = int(x); from = n + 1 < kHalf ? q[n] + (x - n) * (q[n + 1] - q[n]) : 0; }
          float g = sqrtf(from + 1e-20f);
          if (moved) g *= same;
          if (clear) { mean[k] += .06f * (from - mean[k]); g *= makeup * from / (from + c2 * mean[k] + 1e-20f); }      // a band that stands out stays, the haze between goes
          const int t = int(f * kSize) & (kSize - 1), h = t & (kHalf - 1);
          const float sn = t < kHalf ? s.sine[h] : -s.sine[h], cs = t < kHalf ? s.sine[h + kSize / 4] : -s.sine[h + kSize / 4];
          y[k][0] = g * cs; y[k][1] = g * sn;
        }
        s.re[i] = y[0][0] - y[1][1]; s.im[i] = y[0][1] + y[1][0]; s.re[m] = y[0][0] + y[1][1]; s.im[m] = y[1][0] - y[0][1];
      }
      s.mean[0] = mean[0]; s.mean[1] = mean[1];
    } else if (s.stage == 16) {
      for (int i = from; i < to; ++i) { const int j = Turned(i); if (j > i) { std::swap(s.re[i], s.re[j]); std::swap(s.im[i], s.im[j]); } }
    } else if (s.stage < 31) {
      Butterflies(s, s.stage - 17, from, to, -1);
    } else {
      const float g = .6667f / kSize;
      for (int i = from; i < to; ++i) { const uint32_t a = (s.from + kHop + i) & (2 * kSize - 1); const float w = g * s.window[i]; s.out[0][a] += w * s.re[i]; s.out[1][a] += w * s.im[i]; }
    }
    budget -= (to - from) * cost;
    if (to < length) s.cursor = to; else { s.cursor = 0; ++s.stage; }
  }
}

void Mist::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *s_;
  const float decay = mist::DecaySeconds(p), mix = Clip(p[FX_DRYWET], 0, 1) * .5f * kPi, dry = cosf(mix), wet = sinf(mix), width = mist::Width(p), tone = mist::Tone(p);
  const float b = mist::Bright(p), slower = b < 0 ? exp2f(-4.5f * b) : 1 - b;
  if (s.fresh) { s.fresh = false; s.dry = dry; s.wet = wet; s.width = width; }
  // The fading of all bands, a few in each block, so that a turned knob costs no more than one that stands still.
  const bool first = s.decay < 0;
  if (!s.todo && (decay != s.decay || slower != s.slower || tone != s.tone)) { s.decay = decay; s.slower = slower; s.tone = tone; s.todo = kHalf - 1; }
  for (int n = first ? 400 : 24; n > 0 && s.todo; --n) {
    const int i = s.todo--; s.keep[i] = exp2f(-6 * 3.3219281f * (kHop / kFs) * (1 + s.slower * s.slow[i]) / s.decay); s.send[i] = s.tint[i] * sqrtf(1 - s.keep[i]);
    if (s.tone != 0) s.send[i] *= exp2f(s.tone * s.tilt[i]);
  }
  // SEED empties it: gone within 5 ms. Until all is empty nothing is heard, but the cloud takes longer than that to rise anyway.
  const bool seed = p[FX_SEED] > .5f || played > 0;
  if (seed && !s.seed && s.clear >= kSize * 2) s.clear = -1;
  s.seed = seed;
  if (s.clear == -1 && s.gate <= 0) Forget(s);
  if (s.clear >= 0 && s.clear < kSize * 2) {
    const int i = s.clear, n = 512; s.clear += n;
    for (int k = 0; k < 2; ++k) { memset(s.out[k] + i, 0, n * 4); if (i < kHalf) { memset(s.power[k] + i, 0, n * 4); memset(s.rise[k] + i, 0, n * 4); } }
  }
  const bool open = s.clear >= kSize * 2; const float one = 1.0f / size;
  const float d_dry = (dry - s.dry) * one, d_wet = (wet - s.wet) * one, d_width = (width - s.width) * one;
  for (int n = 0; n < size; ++n) {
    const uint32_t a = s.at & (4 * kSize - 1), o = s.at & (2 * kSize - 1);
    s.dry += d_dry; s.wet += d_wet; s.width += d_width;
    s.gate = Clip(s.gate + (open ? 1 : -1) / 240.0f, 0, 1);
    s.in[0][a] = l[n]; s.in[1][a] = r[n];
    const float middle = .5f * (s.out[0][o] + s.out[1][o]), beside = .5f * s.width * (s.out[0][o] - s.out[1][o]), g = s.wet * s.gate;
    l[n] = s.dry * l[n] + g * (middle + beside); r[n] = s.dry * r[n] + g * (middle - beside); s.out[0][o] = s.out[1][o] = 0;
    ++s.at;
    if (!(s.at & (kHop - 1))) {
      s.stage = 0; s.cursor = 0; s.from = s.at; s.mean[0] = s.mean[1] = 0;
      s.lag = int(mist::PreDelay(p) * kFs); s.jump = mist::Jump(p); s.spread = mist::Spread(p); s.swell = mist::Swell(p); s.contrast = mist::Clear(p); s.ratio = p[FX_PITCH] == 0 ? 1 : exp2f(p[FX_PITCH] / 12);
    }
  }
  const int all = 3 * kSize + 28 * kHalf + 6 * kHalf;
  Work(s, all / (kHop / 12 - 4), p);
}

}  // namespace xxl
