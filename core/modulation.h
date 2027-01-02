// Envelopes and modulators of a voice. Apart from the rest, so that the display can draw them with the same code.
#pragma once
#include "core/params.h"
#include "core/shapes.h"
#include "stages/segment_generator.h"
#include "tides2/poly_slope_generator.h"

namespace xxl {

const int kBlock = 12;
const float kRate = 48000.0f;
const float kControlRate = kRate / kBlock;

class AdsrEnvelope {
 public:
  void Init() { stage_ = 6; phase_ = value_ = start_ = 0; }
  float Process(const float* p, bool rising, bool gate, float speed);   // p = first ENVx_TIME parameter
  int slider() const { static const int of[7] = { 4, 0, 5, 1, 2, 3, -1 }; return of[stage_]; }     // the one at work
 private:
  int stage_;
  float phase_, value_, start_;
};

// One of the three envelopes, in any of its types. p = its ENVx_TYPE parameter.
class Envelope {
 public:
  // seed: what VARY draws from
  void Init(uint32_t seed = 0) { adsr_.Init(); tidal_.Init(); stages_.Init(); shape_.Init(seed); Restart(); }
  void Restart() { adsr_.Init(); shape_.Restart(); config_ = type_ = segment_ = -1; }
  // Once per block. n = samples of 31.25 kHz in this block. All times are divided by speed: 1, except for drawing.
  float Process(const float* p, bool rising, bool gate, bool falling, int n, float speed);
  bool running() const { return type_ == ENV_SHAPES && shape_.running(); }      // silent now, but there is more to come
  int segment() const { return segment_; }       // the one at work, -1 = none or not known
 private:
  AdsrEnvelope adsr_;
  tides::PolySlopeGenerator tidal_;
  stages::SegmentGenerator stages_;
  ShapeEnvelope shape_;
  int config_, type_, segment_;
};

// Stages, p = ENVx_TYPE: true for a ramp in a row of ramps, after the first. Its knob sets the level where it ends.
bool LevelKnob(const float* p, int segment);

// One of the two modulators. p = its MODx_RATE parameter.
class Modulator {
 public:
  void Init() { tides_.Init(); }
  float Process(const float* p, float hz, const float* ramp, bool rising, bool gate);      // ramp: place in the song, or null
 private:
  tides::PolySlopeGenerator tides_;
};
float ModHz(const float* p, float tempo);

}  // namespace xxl
