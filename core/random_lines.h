#pragma once
#include <cstdint>
#include <memory>
namespace xxl {
struct RandomSettings {
  float spread, bias, steps, jitter, deja_vu, gate_bias, width;
  int gates, scale, length;
  bool wide;
};
class RandomLines {
 public:
  RandomLines();
  ~RandomLines();
  void Init(uint32_t seed);
  // position counts clock ticks. Lines 0 and 1 follow the gate model, line 2 plays every tick. 1 volt = 1 octave.
  // step: how far the position normally moves from one call to the next. The rate may change at any time.
  void Process(const RandomSettings& s, double position, double step, bool jump, bool* gate, float* volts);
  static float Draw(float uniform, float spread, float bias);      // 0..1, the distribution behind SPREAD and BIAS
  static float ToScale(float pitch, float root, int scale);        // the nearest important note of the scale
  // The note nearest to pitch + offset that is not more than reach away from pitch: its own octaves, and the notes of the
  // scale, all of them with few = 0 and only the most important ones towards 1.
  static float Nearest(float pitch, float offset, float reach, float root, int scale, float few);
 private:
  struct Impl;
  std::unique_ptr<Impl, void (*)(Impl*)> d;
};
}
