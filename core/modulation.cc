#include "core/modulation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "stages/resources.h"

namespace xxl {

using std::max;
using std::min;
using stmlib::GateFlags;

// Knob position that gives a Stages segment this length.
static float StagesRate(float seconds) {
  const float f = 1.0f / (max(seconds, .0005f) * 31250.0f);
  int lo = 0, hi = LUT_ENV_FREQUENCY_SIZE - 1;      // the table falls
  while (hi - lo > 1) { const int m = (lo + hi) / 2; (stages::lut_env_frequency[m] > f ? lo : hi) = m; }
  return hi / 2048.0f;
}

// A value the rest can use: finite and not far outside the normal range. Looks at the bits, since the
// compiler is told that all numbers are finite.
static inline float Safe(float x) {
  union { float f; uint32_t i; } u = { x };
  return (u.i & 0x7fffffff) < 0x40000000 ? x : (u.i & 0x7f800000) == 0x7f800000 ? 0.0f : x < 0 ? -2.0f : 2.0f;   // within +/-2
}

// ---- envelopes -------------------------------------------------------------

// Same curve law as Stages: 0.5 is straight.
static float Warp(float t, float curve) {
  curve -= 0.5f;
  const bool flip = curve < 0.0f;
  if (flip) t = 1.0f - t;
  const float a = 128.0f * curve * curve;
  t = (1.0f + a) * t / (1.0f + a * t);
  return flip ? 1.0f - t : t;
}

enum { P_TIME = 0, P_SHAPE = 1, P_SEG = 2, P_NEXT = 3 };   // layout of one segment in the table

float AdsrEnvelope::Process(const float* p, bool rising, bool gate, float speed) {
  // Sliders: attack, decay, sustain, release, delay, hold.
  // Stages: 0 delay, 1 attack, 2 hold, 3 decay, 4 sustain, 5 release, 6 off.
  const float sustain = p[2 * P_NEXT];
  if (rising) { stage_ = p[4 * P_NEXT] > .005f ? 0 : 1; phase_ = 0; start_ = value_; }
  if (!gate && stage_ < 5) { stage_ = 5; phase_ = 0; start_ = value_; }
  static const int slider[6] = { 4, 0, 5, 1, 2, 3 };
  for (int guard = 0; guard < 3; ++guard) {
    if (stage_ == 6) return value_ = 0;
    if (stage_ == 4) return value_ += .02f * (sustain - value_);
    const float* s = p + slider[stage_] * P_NEXT;
    if (stage_ == 2 && s[P_TIME] < .005f) { stage_ = 3; phase_ = 0; start_ = 1; continue; }
    phase_ += 1.0f / max(EnvSeconds(s[P_TIME]) * kControlRate / speed, 1.0f);
    const float t = Warp(min(phase_, 1.0f), stage_ == 1 ? s[P_SHAPE] : 1.0f - s[P_SHAPE]);
    const bool done = phase_ >= 1.0f;
    switch (stage_) {
      case 0: value_ = start_; break;
      case 1: value_ = start_ + (1.0f - start_) * t; break;
      case 2: value_ = 1.0f; break;
      case 3: value_ = start_ + (sustain - start_) * t; break;
      case 5: value_ = start_ * (1.0f - t); break;
    }
    if (done) { ++stage_; phase_ = 0; start_ = value_; }
    return value_;
  }
  return value_;
}

bool LevelKnob(const float* p, int i) {
  const float* type = p + 1 + P_SEG;
  if (type[i * P_NEXT] > .5f || i + 1 >= int(p[ENV1_COUNT - ENV1_TYPE]) || type[(i + 1) * P_NEXT] > .5f) return false;
  for (int k = 0; k < i; ++k) if (type[k * P_NEXT] < .5f) return true;
  return false;
}

float Envelope::Process(const float* p, bool rising, bool gate, bool falling, int n, float speed) {
  const float* t = p + 1;
  const int type = int(p[0]);
  const bool changed = type != type_;
  type_ = type;
  float v = 0;
  if (type == 0) {
    if (changed) adsr_.Init();
    v = adsr_.Process(t, rising || (changed && gate), gate, speed);
    segment_ = adsr_.slider();
  } else if (type == 1) {
    stages::segment::Configuration c[6];
    const int count = int(p[ENV1_COUNT - ENV1_TYPE]);
    int from = int(p[ENV1_LOOP_FROM - ENV1_TYPE]), to = int(p[ENV1_LOOP_TO - ENV1_TYPE]);
    if (from > to) std::swap(from, to);
    int key = count;
    for (int i = 0; i < count; ++i) {
      c[i].type = stages::segment::Type(int(t[i * P_NEXT + P_SEG]));
      c[i].loop = from > 0 && (i + 1 == from || i + 1 == to);
      key = key * 8 + c[i].type * 2 + c[i].loop;
      const bool ramp = c[i].type == stages::segment::TYPE_RAMP;
      const float shape = min(t[i * P_NEXT + P_SHAPE], .998f);     // the tables of Stages end just before 1
      // On falling ramps a low knob gives a fast start, like the ADSR.
      const bool falls = ramp && i > 0 && !LevelKnob(p, i);      // but a level goes up with the knob
      stages_.set_segment_parameters(i,
          ramp ? StagesRate(EnvSeconds(t[i * P_NEXT + P_TIME]) / speed) : t[i * P_NEXT + P_TIME],
          c[i].type == stages::segment::TYPE_HOLD ? StagesRate(EnvSeconds(shape) / speed) : falls ? 1.0f - shape : shape);
    }
    if (changed || key != config_) {
      config_ = key;
      stages_.Configure(true, c, count);
      rising = rising || gate;
    }
    GateFlags g[16];
    for (int i = 0; i < n; ++i) g[i] = gate ? stmlib::GATE_FLAG_HIGH : stmlib::GATE_FLAG_LOW;
    if (rising) g[0] = GateFlags(g[0] | stmlib::GATE_FLAG_RISING);
    else if (falling) g[0] = GateFlags(g[0] | stmlib::GATE_FLAG_FALLING);
    stages::SegmentGenerator::Output o[16];
    stages_.Process(g, o, n);
    v = o[n - 1].value;
    segment_ = count == 1 ? 0 : o[n - 1].segment < count ? int(o[n - 1].segment) : -1;
  } else if (type == ENV_SHAPES) {
    if (changed) shape_.Restart();
    v = shape_.Process(t, rising || (changed && gate), gate, speed);
    segment_ = -1;
  } else {
    if (changed) tidal_.Init();
    const float mode = t[5 * P_NEXT];
    const tides::RampMode rm = mode < .33f ? tides::RAMP_MODE_AR : mode < .67f ? tides::RAMP_MODE_AD : tides::RAMP_MODE_LOOPING;
    GateFlags g = gate ? stmlib::GATE_FLAG_HIGH : stmlib::GATE_FLAG_LOW;
    if (rising || (changed && gate)) g = GateFlags(g | stmlib::GATE_FLAG_RISING);
    else if (falling) g = GateFlags(g | stmlib::GATE_FLAG_FALLING);
    tides::PolySlopeGenerator::OutputSample o;
    tidal_.Render(rm, tides::OUTPUT_MODE_SLOPE_PHASE, tides::RANGE_CONTROL,
        min(speed / (EnvSeconds(t[0]) * kControlRate), .25f),
        t[P_NEXT], t[2 * P_NEXT], t[3 * P_NEXT], .5f, &g, NULL, &o, 1);
    v = rm == tides::RAMP_MODE_LOOPING ? o.channel[0] * .1f + .5f : o.channel[0] * .125f;
    v *= 1.0f - t[4 * P_NEXT];     // slider 5: 0 = full level
    segment_ = -1;
  }
  return Safe(v);
}

// ---- modulators ------------------------------------------------------------

enum { RATE, SHAPE, SLOPE, SMOOTH, SHIFT, RANGE, CYCLE, SYNC };

float ModHz(const float* p, float tempo) {
  if (int(p[SYNC])) return tempo / 60.0f / SyncBeats(int(p[SYNC]));
  return (p[RANGE] > .5f ? 1.0f : .02f) * exp2f(p[RATE] * 10.0f);      // 0.02 to 20 Hz, or 1 to 1000 Hz
}

float Modulator::Process(const float* p, float hz, const float* ramp, bool rising, bool gate) {
  const bool cycle = p[CYCLE] > .5f;
  GateFlags g = gate ? stmlib::GATE_FLAG_HIGH : stmlib::GATE_FLAG_LOW;
  if (rising && !cycle) g = GateFlags(g | stmlib::GATE_FLAG_RISING);
  // At the left end SMOOTH takes the whole wave away, and the modulator seems to be broken. So the last part stops at a soft wave.
  const float smooth = cycle && p[SMOOTH] < .18f ? .14f + p[SMOOTH] * (.04f / .18f) : p[SMOOTH];
  tides::PolySlopeGenerator::OutputSample o;
  tides_.Render(cycle ? tides::RAMP_MODE_LOOPING : tides::RAMP_MODE_AD,
      tides::OUTPUT_MODE_SLOPE_PHASE, tides::RANGE_CONTROL,
      min(hz / kControlRate, .25f), p[SLOPE], p[SHAPE], smooth, .5f + .5f * p[SHIFT], &g, cycle ? ramp : NULL, &o, 1);
  return Safe(cycle ? o.channel[3] * .2f : o.channel[3] * .125f);
}

}  // namespace xxl
