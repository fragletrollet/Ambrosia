// Computer models of the analog parts: Blades-type drive, wavefolder and filter,
// Blinds-type multiplier, Veils-type VCAs, and the Shelves-type output equaliser.
// Approximations of our own schematics. Nothing here has been compared with real hardware.
#pragma once
#include "core/voice.h"

namespace xxl {

// Runs at 96 kHz between the same half-band filters as the digital multiplier.
class AnalogVoice {
 public:
  void Init();
  void Process(const ToAnalog& in, float* left, float* right);   // adds nothing, writes kBlock samples
 private:
  template <bool mix> void Run(const ToAnalog& in, float* left, float* right);
  float Shape(float x) const;
  Upsampler up_, up_post_;
  Downsampler down_;
  float gain_, fold_, g_, k_, lp_, bp_, hp_, dry_, left_, right_;
  float s1_, s2_, ac_x_, ac_y_, shape_z_;
  bool first_;
};

class OutputEq {
 public:
  void Init(float rate);
  void Process(const float* p, float* l, float* r, int size);
 private:
  float rate_, mix_;
  float value_[10];
  float z_[4][2][2];
  bool first_;
};

}  // namespace xxl
