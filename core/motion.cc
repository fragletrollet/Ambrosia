#include "core/motion.h"

#include <algorithm>
#include <cmath>

#include "core/modulation.h"

namespace xxl {

using std::max;
using std::min;

const char* const kMotionNames[kNumMotions] = { "FUNCTION GEN", "S&H", "1/F NOISE", "PENDULUM", "BURST", "DAMPED OSC", "TRIPLE SINE" };

const char* MotionKnob(int motion, int knob) {
  static const char* const names[kNumMotions][3] = { { nullptr, nullptr, nullptr }, { "LOOP", "DISTRIBUTION", "SLEW / DROOP" }, { "ROUGHNESS", "SKEW", nullptr },
    { "DRIVE", "BIAS", nullptr }, { "PULSES", "ACCELERATION", "PULSE SHAPE" }, { "CYCLES", "DECAY", nullptr }, { "SINES 2 + 3", "SKEW", "NOISE" } };
  return motion > 0 && motion < kNumMotions && knob >= 1 && knob <= 3 ? names[motion][knob - 1] : nullptr;
}

namespace {
enum { RATE, SHAPE, SLOPE, SMOOTH, SHIFT, RANGE, CYCLE, SYNC };
const float kTurn = 6.2831853f;
// Free, a tide takes 72 times as long as a wave: 3.6 seconds to an hour.
const float kTide = 1 / 72.0f;
inline float Clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline float Ease(float t) { return t * t * (3 - 2 * t); }
inline float Round(float x) { x = Clamp(x, -1, 1); return x * (1.5f - .5f * x * x); }      // full scale without a corner
// A sine between two low waters, that takes its time on the way up or on the way down.
float Tide(double at, float rise) {
  const float t = float(at - floor(at));
  return -cosf(kTurn * (t < rise ? .5f * t / rise : .5f + .5f * (t - rise) / (1 - rise)));
}
}  // namespace

float MotionHz(int motion, const float* p, float tempo) { return ModHz(p, tempo) * (motion == MOTION_MOON && !int(p[SYNC]) ? kTide : 1.0f); }

void Motion::Clear() {
  n_ = -1000000; last_ = at_; value_ = start_ = to_ = offset_ = x_ = y_ = anchor_ = low_[0] = low_[1] = 0; used_ = 0;
  for (float& r : ring_) r = 0;
}

// On to the next group of eight: what REPEATS keeps begins with its first one.
void Motion::Restart() {
  at_ = last_ = floor(at_ / 8 + 1) * 8;
  if (kind_ == MOTION_PENDULUM) { x_ = .3f * Draw(long(at_), 5); y_ = 0; }
  if (kind_ == MOTION_MOON) at_ = last_ = 0;
}

float Motion::Draw(long n, int what) const {
  uint32_t h = seed_ + uint32_t(n) * 0x85ebca6bu + uint32_t(what) * 0xc2b2ae35u;
  h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
  return int32_t(h) * (1 / 2147483648.0f);
}

float Motion::Noise(double at, int what, float lean) const {
  const double whole = floor(at); const long n = long(whole);
  const float a = Draw(n, what), b = Draw(n + 1, what), part = 1 - .9f * max(0.0f, b > a ? -lean : lean);
  return a + (b - a) * Ease(min(1.0f, float(at - whole) / part));
}

// SMOOTHNESS as for a wave: rounder to the left, folded to the right. hz: how fast it moves.
float Motion::Soft(float x, float smooth, float hz) {
  const float by = max(0.0f, 1 - 2 * smooth);
  const float k = min(1.0f, kTurn * hz * .6f * exp2f(6 * (1 - by)) / kControlRate);
  low_[0] += k * (x - low_[0]); low_[1] += k * (low_[0] - low_[1]);
  if (by > 0) {
    x += min(1.0f, 5 * by) * (low_[1] * (1 + .35f * by) - x);
    const float over = fabsf(x) - .7f;      // what was lost is made up for, and never cut off flat
    if (over > 0) x = (x < 0 ? -1 : 1) * (.7f + .3f * over / (over + .3f) * 1.15f);
  }
  if (smooth > .5f) { const float f = 2 * smooth - 1; x += min(1.0f, 4 * f) * (sinf(1.5707963f * x * (1 + 3 * f)) - x); }
  return Clamp(x, -1, 1);
}

float Motion::Process(int kind, const float* p, float hz, const double* place, bool playing, bool rising, const float* from) {
  const bool other = kind != kind_;
  if (other) { kind_ = kind; Clear(); }
  const bool starts = playing && !playing_, cycle = p[CYCLE] > .5f;
  playing_ = playing;
  const float shape = Clamp(p[SHAPE], 0, 1), slope = Clamp(p[SLOPE], 0, 1), smooth = Clamp(p[SMOOTH], 0, 1), by = min(hz / kControlRate, .25f), shift = .5f * p[SHIFT];
  if (starts) { at_ = 0; round_ = 0; Clear(); }      // a song that is played again sounds the same
  else at_ += by;
  if (cycle && place) at_ = *place;
  const bool note = !cycle && rising;
  if (note) { at_ = last_ = 0; ++round_; }
  if (kind == MOTION_PENDULUM && (other || starts || note)) { x_ = .3f * Draw(round_, 5); y_ = 0; }      // let go a little differently each time: a chord is never one pendulum
  const float went = at_ > last_ && at_ - last_ < .3 ? float(at_ - last_) : by;
  last_ = at_;
  // Which cycle this is, and how far into it. Without CYCLE every note has one, and some of them rest at its end.
  const double at = at_ + shift, whole = floor(at);
  const long n = cycle ? long(whole) : round_;
  const float t = cycle ? float(at - whole) : float(at < 0 ? 0 : at > 1 ? 1 : at);
  const bool fresh = n != n_;
  n_ = n;
  const float lean = 2 * slope - 1;

  switch (kind) {
    case MOTION_SH: {
      if (fresh) {
        float& kept = ring_[n & 7]; const int bit = 1 << (n & 7);
        if (!(used_ & bit) || .5f + .5f * Draw(n, 1) >= shape * shape) { kept = from ? Clamp(*from, -1, 1) : Draw(n, 0); used_ |= bit; }
        start_ = value_;
        if (slope < .5f) {      // small steps that still get everywhere
          const float stay = -.97f * lean;
          to_ = Clamp(stay * to_ + (from ? 1 - stay : sqrtf(1 - stay * stay)) * kept, -1, 1);
        } else to_ = kept == 0 ? 0 : (kept < 0 ? -1 : 1) * powf(fabsf(kept), 1 / (1 + 5 * lean));
      }
      if (smooth < .5f) { const float way = 1 - 2 * smooth; value_ = start_ + (to_ - start_) * Ease(min(1.0f, t / way)); }
      else { const float leak = 2 * smooth - 1; value_ = to_ * expf(-6 * leak * leak * t); }      // an old capacitor
      return value_;
    }
    case MOTION_ROAM: {
      const double where = cycle ? at : round_ + double(t);
      const float finer = .1f + .65f * shape; float sum = 0, size = 0, a = 1;
      for (int k = 0; k < 4; ++k, a *= finer) { sum += a * Noise(where * (1 << k), 8 + k, lean); size += a * a; }
      float x = Round(.9f * sum / sqrtf(size));
      if (note) offset_ = value_ - x;      // a note goes on from where the last one was
      value_ = x + (cycle ? 0 : offset_ * (1 - Ease(t)));
      return Soft(value_, smooth, 2 * hz);
    }
    case MOTION_PENDULUM: {      // pushed in time with the cycle, and with friction. Pushed harder it goes over the top, and the hand never
      // pushes twice alike: by itself it falls back into a pattern of two to eight swings at many places of the knob
      const float push = (.35f + 2.6f * shape - 1.45f * shape * shape) * (1 + .25f * shape * Draw(n, 6)), time = went * 1.5f * kTurn;
      const int steps = int(time / .12f) + 1; const float dt = time / steps, turn = went * kTurn / steps;
      float angle = kTurn * float(at_ - floor(at_)) - went * kTurn;
      for (int i = 0; i < steps; ++i) { angle += turn; y_ += dt * (push * cosf(angle) - .5f * y_ - sinf(x_) + .35f * lean); x_ += dt * y_; }
      if (x_ > kTurn) x_ -= 2 * kTurn; else if (x_ < -kTurn) x_ += 2 * kTurn;      // half the angle is heard, so two turns are one
      const float calm = 1 - shape, side = 3.1415927f * shift;      // SHIFT looks at it from another side
      return Soft(Round((cosf(side) * .8f * sinf(.5f * x_) + sinf(side) * .25f * y_) * (1 + 2.5f * calm * calm * calm * calm)), smooth, 2 * hz);
    }
    case MOTION_FLURRY: {
      float want = 0;
      const bool any = cycle ? Draw(n, 1) > -.6f : n > 0;      // one in five is left out
      const int hits = 1 + int(shape * 11 * (.75f + .25f * Draw(n, 2)) + .5f);
      const float length = (.45f + .17f * Draw(n, 3)) * min(1.0f, .25f + .15f * hits), power = exp2f(-1.3f * lean), jitter = .35f * (1 - fabsf(lean));
      if (any && t < 1) {
        const auto Place = [&](int i) { const float u = (i + (i > 0 && i < hits ? jitter * Draw(n, 16 + i) : 0)) / hits; return length * powf(u, power); };
        float a = 0, b = Place(1); int i = 0;
        while (i < hits && t >= b) { ++i; a = b; b = Place(i + 1); }
        if (i < hits) {
          const float u = (t - a) / max(b - a, 1e-5f), down = 1 - u, sharp = 2 * smooth, loud = i ? .7f + .3f * Draw(n, 40 + i) : 1;
          const float swell = sinf(3.1415927f * u);
          want = loud * (sharp < 1 ? swell * swell + sharp * (down * down - swell * swell) : powf(down, 2 + 14 * (sharp - 1)));
        }
      }
      const float most = .25f;      // an edge of 1 ms, as in SHAPES
      value_ += Clamp(want - value_, -most, most);
      return value_;
    }
    case MOTION_SPRING: {
      const float swings = exp2f(4 * shape), turn = min(went * kTurn * swings, 1.5f), fades = expf(-went / (.08f * exp2f(5.5f * slope)));
      const float c = cosf(turn) * fades, s = sinf(turn) * fades, x = x_;
      x_ = c * x + s * y_; y_ = c * y_ - s * x;
      if (from) { const float a = Clamp(*from, -1, 1); x_ -= a - anchor_; anchor_ = a; }      // it hangs on that source, and comes after it
      else {
        anchor_ *= .99f;
        if (fresh && (cycle || round_)) { const float k = Draw(n, 0); y_ += k < 0 ? -.55f + .45f * k : .55f + .45f * k; const float big = sqrtf(x_ * x_ + y_ * y_); if (big > 1) { x_ /= big; y_ /= big; } }
      }
      return Soft(Round((from ? .62f : .72f) * (anchor_ + x_)), smooth, hz * swings);
    }
    case MOTION_MOON: {
      // The tide of the moon, that of the sun, which comes and goes in step with it once in 28 tides, and the one that makes every second high water lower.
      const float rise = .5f + .42f * lean;
      float x = Tide(at, rise) + shape * (.85f * Tide(at * 1.0350501, rise) + .4f * Tide(at * .5189256, rise));
      x = x / (1 + 1.1f * shape) + .4f * smooth * smooth * Noise(at * 61, 1, 0);
      return Clamp(x, -1, 1);
    }
  }
  return 0;
}

}  // namespace xxl
