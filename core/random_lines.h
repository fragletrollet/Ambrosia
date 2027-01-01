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
  void Process(const RandomSettings& s, double position, bool jump, bool* gate, float* volts);
 private:
  struct Impl;
  std::unique_ptr<Impl, void (*)(Impl*)> d;
};
}
