#include "core/curves.h"

#include <algorithm>
#include <cmath>

#include "core/modulation.h"
#include "core/motion.h"

namespace xxl {

using std::max;
using std::min;

enum { RAMP, STEP, HOLD };
static int Type(const float* p, int i) { return int(p[1 + 3 * i + 2]); }
static int Count(const float* p) { return int(p[ENV1_COUNT - ENV1_TYPE]); }
static void Loop(const float* p, int* from, int* to) {      // first and last segment of the loop, or -1
  *from = int(p[ENV1_LOOP_FROM - ENV1_TYPE]) - 1; *to = int(p[ENV1_LOOP_TO - ENV1_TYPE]) - 1;
  if (*from > *to) std::swap(*from, *to);
  const int n = Count(p);
  if (*to >= n) *to = *from;                 // a mark beyond the last segment does not count
  if (*from < 0) *from = *to;                // the same for a mark that is off
  if (*from >= n) *from = *to = -1;
}

SegmentUse KnobUse(const float* p, int i) {
  const int n = Count(p);
  if (i >= n) return USE_OFF;
  if (n == 1) return USE_OTHER;
  int from, to; Loop(p, &from, &to);
  if (Type(p, i) == STEP) return USE_GLIDE;
  if (Type(p, i) == HOLD) return i == from && i == to ? USE_HELD : USE_LENGTH;
  return LevelKnob(p, i) ? USE_END : USE_CURVE;
}

// Collects the values into columns.
struct Plot {
  Curve* c; int height, total, at; float low, span; int last;
  Plot(Curve* curve, int h, int ticks, float lo, float hi) : c(curve), height(h), total(ticks), at(0), low(lo), span(hi - lo), last(-1) {
    for (int i = 0; i < Curve::WIDTH; ++i) { c->low[i] = 255; c->high[i] = 0; c->segment[i] = -1; }
    c->zero = lo < 0 ? Row(0) : -1; c->key_up = -1; c->num_next = 0;
  }
  int Row(float v) const { return max(0, min(height - 1, int((v - low) / span * (height - 1) + .5f))); }
  int Column() const { return min(int(Curve::WIDTH) - 1, int(int64_t(at) * Curve::WIDTH / total)); }
  void Add(float v, int segment) {
    const int x = Column(), y = Row(v);
    // A line from the last dot, also where the value jumps.
    c->low[x] = uint8_t(min(int(c->low[x]), last < 0 ? y : min(y, last < y ? last + 1 : last)));
    c->high[x] = uint8_t(max(int(c->high[x]), last < 0 ? y : max(y, last > y ? last - 1 : last)));
    c->segment[x] = (signed char)(segment); last = y; ++at;
  }
};

// The steps of the time scale, in seconds.
static const float kWindows[] = { .002f, .005f, .01f, .02f, .05f, .1f, .2f, .5f, 1, 2, 5, 10, 20, 50, 100, 200, 400 };
enum { kNumWindows = sizeof(kWindows) / sizeof(kWindows[0]) };
// length: what has to be seen. It may fill from least to most of the picture, and at most start of a new one.
static float Window(float before, float length, float least, float most, float start, int smallest) {
  int i = -1;
  for (int k = smallest; k < kNumWindows; ++k) if (kWindows[k] == before) i = k;
  if (i >= 0 && length <= most * before && (length >= least * before || i == smallest)) return before;
  for (i = smallest; i < kNumWindows - 1 && length > start * kWindows[i]; ++i) {}
  return kWindows[i];
}

void DrawEnvelope(const float* p, int height, Curve* c, float* window) {
  // How long the parts take: before the key is let go, and after.
  const int type = int(p[0]);
  float on = 0, off = 0; int steps = 0; bool waits = true;
  const float* t = p + 1;
  if (type == 0) {
    on = EnvSeconds(t[0]) + EnvSeconds(t[3]);
    if (t[12] > .005f) on += EnvSeconds(t[12]);
    if (t[15] >= .005f) on += EnvSeconds(t[15]);
    off = EnvSeconds(t[9]);
  } else if (type == 1) {
    const int n = Count(p); int from, to; Loop(p, &from, &to);
    for (int i = 0; i < n; ++i) {
      const float* s = t + 3 * i; const int kind = Type(p, i); const bool looped = i >= from && i <= to;
      float time = kind == RAMP ? EnvSeconds(s[0]) : kind == HOLD && !(from == i && to == i && n > 1) ? EnvSeconds(min(s[1], .998f)) : 0;
      if (kind == STEP) steps += looped && from != to ? 2 : 1;
      if (looped && (from != to || n == 1 || (kind == RAMP && to == n - 1))) time *= 2;        // show that it repeats
      (to >= 0 && i > to ? off : on) += time;
    }
    waits = to >= 0 && to < n - 1;
    if (steps) { on += off; off = 0; waits = false; }
    if (!waits && !steps && from >= 0 && from == to && Type(p, to) == HOLD) waits = true;
  } else if (type == ENV_SHAPES) {
    const float time = ShapeSeconds(t[0]), up = ShapeKeyUp(t); const int hold = ShapeHold(t[15]);
    if (hold == HOLD_KEY) { on = time * up; off = time * (1 - up); } else { on = hold == HOLD_ONCE ? time : 2 * time; waits = false; }
  } else {
    const float time = EnvSeconds(t[0]), mode = t[15];
    if (mode < .33f) { on = time * t[3]; off = time * (1 - t[3]); }
    else { on = mode < .67f ? time : 2 * time; waits = false; }
  }
  // What is between them has a fixed part of the picture: the key that is held, or the pauses between the notes.
  const float rest = steps ? min(.12f, .5f / steps) : waits ? .15f : .02f, space = 1 - rest * (steps ? steps : 1);
  const float seconds = *window = Window(*window, on + off, .2f * space, space, space, 4), plateau = rest * seconds;
  // Short ones are slowed down and long ones are played fast: 4 to 32 blocks in each column.
  const float ticks = seconds * kControlRate, want = max(4.0f * Curve::WIDTH, min(32.0f * Curve::WIDTH, ticks)), speed = ticks / want;
  const int key_up = waits ? int((on + plateau) * kControlRate / speed) : int(want) + 1, pause = int(plateau * kControlRate / speed);

  Envelope e; e.Init();
  float plain[kEnvStride]; std::copy(p, p + kEnvStride, plain);
  if (type == ENV_SHAPES) plain[13] = 0;      // without what VARY draws
  p = plain;
  Plot plot(c, height, int(want), 0, 1);
  c->seconds = seconds;
  float slow = 0; int in_step = 0, before = -1;
  while (plot.at < plot.total) {
    bool rising = plot.at == 0;
    const bool gate = plot.at < key_up, falling = plot.at == key_up;
    if (falling) c->key_up = plot.Column();
    if (in_step > pause) { rising = true; in_step = 0; if (c->num_next < 8) c->next[c->num_next++] = plot.Column(); }
    slow += 31250.0f / kControlRate;
    const int n = int(slow); slow -= n;
    const float v = e.Process(p, rising, gate, falling, n, speed);
    const int s = e.segment();
    in_step = type == 1 && steps && s >= 0 && Type(p, s) == STEP && s == before ? in_step + 1 : 0;
    before = s;
    plot.Add(v, s);
  }
}

// As many cycles as it takes to see what it does, and the same ones while a knob turns.
static void DrawMotion(const float* p, float hz, int height, Curve* c, float* window, int motion, bool hears) {
  static const float many[kNumMotions] = { 1, 16, 10, 10, 5, 4, 30 }, once[kNumMotions] = { 1, 1.5f, 1.5f, 10, 1.2f, 4, 3 };
  const bool cycle = p[MOD1_CYCLE - MOD1_RATE] > .5f; const int ticks = 16 * Curve::WIDTH;
  const float cycles = (cycle ? many : once)[motion], by = cycles * kControlRate / ticks;
  Motion m; m.Init(3);
  Plot plot(c, height, ticks, motion == MOTION_FLURRY ? 0 : -1, 1);
  for (int i = 0; i < ticks; ++i) { const float heard = .9f * sinf(18.85f * i / ticks); plot.Add(m.Process(motion, p, by, nullptr, false, i == 0, hears ? &heard : nullptr), -1); }
  c->seconds = *window = cycles / hz;
}

void DrawModulator(const float* p, float tempo, int height, Curve* c, float* window, int motion, bool hears) {
  if (motion > 0 && motion < kNumMotions) { DrawMotion(p, MotionHz(motion, p, tempo), height, c, window, motion, hears); return; }
  const bool cycle = p[MOD1_CYCLE - MOD1_RATE] > .5f;
  const int ticks = 8 * Curve::WIDTH;
  // One cycle at least, and twenty at most: the waves come closer together as RATE goes up.
  const float length = 1 / ModHz(p, tempo);
  *window = Window(*window, length, cycle ? .05f : .15f, cycle ? 1.0f : .87f, cycle ? .34f : .87f, 0);
  const float cycles = *window / length, hz = cycles * kControlRate / ticks;
  Modulator m; m.Init();
  // The smoothing needs a moment to settle: start some whole cycles early.
  float ramp = 0;
  const int early = int(max(1.0f, floorf(cycles)) * ticks / cycles + .5f);
  if (cycle) for (int i = 0; i < early; ++i) { m.Process(p, hz, &ramp, false, true); ramp += hz / kControlRate; if (ramp >= 1) ramp -= 1; }
  Plot plot(c, height, ticks, cycle ? -1 : 0, 1);
  ramp = 0;
  for (int i = 0; i < ticks; ++i) { plot.Add(m.Process(p, hz, &ramp, i == 0, true), -1); ramp += hz / kControlRate; if (ramp >= 1) ramp -= 1; }
  c->seconds = *window;
}

const char* WaveName(const float* p) {
  if (p[MOD1_CYCLE - MOD1_RATE] < .5f) return "ONE SHOT";
  enum { N = 64 };
  Modulator m; m.Init();
  float w[N], ramp = 0, mean = 0, power = 0;
  for (int i = 0; i < 3 * N; ++i) { w[i % N] = m.Process(p, kControlRate / N, &ramp, false, true); ramp += 1.0f / N; if (ramp >= 1) ramp -= 1; }
  for (float x : w) mean += x / N;
  for (float& x : w) { x -= mean; power += x * x; }
  static const char* const names[5] = { "SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE" };
  float best = 0; int found = 0;
  for (int k = 0; k < 5; ++k) for (int shift = 0; shift < N; ++shift) {
    float sum = 0, size = 0;
    for (int i = 0; i < N; ++i) {
      const float t = ((i + shift) % N + .5f) / N, v = k == 0 ? sinf(t * 6.2831853f) : k == 1 ? 1 - 4 * fabsf(t - .5f) : k == 2 ? 2 * t - 1 : k == 3 ? 1 - 2 * t : t < .5f ? 1 : -1;
      sum += v * w[i]; size += v * v;
    }
    const float match = sum / sqrtf(size * power + 1e-9f);
    if (match > best) { best = match; found = k; }
  }
  if (best > .975f) return names[found];
  return p[MOD1_SMOOTH - MOD1_RATE] > .6f ? "FOLDED" : "CURVED";
}

}  // namespace xxl
