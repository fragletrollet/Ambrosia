// SPECTRAL LP, a TYPE of FILTER 2: the low-pass and the spectral AM of RAZOR (core/shoal.h) for any sound: RADIO MUSIC, a piano, every oscillator.
// Nothing is analysed. The AM does not depend on the sound, so it is a time-varying equaliser: 40 minimum-phase bells from 30 Hz to 19.7 kHz, and the
// low-pass is 8 poles in series behind them. There is no window, and the delay is 39 samples (0.8 ms). Own code. 48 kHz, no allocation.
#pragma once
#include <cstdint>

namespace xxl {

float SpectralHz(float cutoff);      // 0..1: 40 Hz to 20 kHz, and no low-pass at 1

class SpectralFilter {
 public:
  void Init(uint32_t seed);
  void Start();                      // no sound of the last note is left. The surface itself goes on
  void Strike(float velocity);       // a note strikes the surface
  // am: 0..1. rate: 0..1. keep: below this, in Hz, there is less AM, so that the tone of the note stays
  void Process(const float* in, float* out, float cutoff, float am, float rate, float keep, int n);
 private:
  #ifdef __ARM_ARCH_7EM__
  enum { kTicks = 4 };               // blocks between two looks at the knobs and the surface: 1000 looks a second on the voice card
#else
  enum { kTicks = 2 };
#endif
  enum { kBands = 40, kModes = 20, kPoles = 4 };
  float Noise() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  void Surface(float rate);
  void Look(float am, float keep, float cut, int n);
  struct alignas(16) Row { float v[kBands]; };
  Row x_, low_, band_, a_, m_, da_, dm_, to_a_, to_m_;
  float place_[kModes], speed_[kModes];
  float pole_[kPoles][2], g_, through_, loud_, in_, out_;
  int tick_; uint32_t seed_; bool fresh_;
};

}  // namespace xxl
