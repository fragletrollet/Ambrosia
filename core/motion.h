// What a modulator or an LFO can be instead of a wave: six ways of moving that are never quite the same twice, and still play
// the same again when the song is played again. Everything is counted in cycles, so that FREQUENCY and SYNC mean what they mean for a wave.
#pragma once
#include <cstdint>

namespace xxl {

enum { MOTION_WAVE, MOTION_SH, MOTION_ROAM, MOTION_PENDULUM, MOTION_FLURRY, MOTION_SPRING, MOTION_MOON, kNumMotions };
extern const char* const kMotionNames[kNumMotions];
inline bool Listens(int motion) { return motion == MOTION_SH || motion == MOTION_SPRING; }      // FROM does something
// What SHAPE, SLOPE and SMOOTHNESS are there. knob: 1, 2 or 3, as they come after FREQUENCY. Null: the name on the panel.
const char* MotionKnob(int motion, int knob);
// Cycles a second. p = MODx_RATE parameter.
float MotionHz(int motion, const float* p, float tempo);

class Motion {
 public:
  void Init(uint32_t seed) { seed_ = seed * 0x9e3779b9u + 0x7f4a7c15u; kind_ = -1; playing_ = false; at_ = 0; round_ = 0; Clear(); }
  void Restart();            // an LFO with RESTART on, at every note
  // Once per block. hz: from MotionHz. place: where the song is, in cycles, or null. rising: a note starts.
  // from: the value of the source it listens to, or null. Gives -1 to 1, and FLURRY 0 to 1.
  float Process(int motion, const float* p, float hz, const double* place, bool playing, bool rising, const float* from);
 private:
  void Clear();
  float Draw(long n, int what) const;      // -1 to 1, always the same for the same n
  float Noise(double at, int what, float lean) const;
  float Soft(float x, float smooth, float hz);
  uint32_t seed_;
  int kind_; long n_, round_; double at_, last_;
  float value_, start_, to_, offset_, x_, y_, anchor_, low_[2], ring_[8];
  unsigned char used_;
  bool playing_;
};

}  // namespace xxl
