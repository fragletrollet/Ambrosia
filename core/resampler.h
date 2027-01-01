// Streaming stereo sample rate converter: windowed sinc, 32 taps.
#pragma once
#include <vector>

namespace xxl {

class Resampler {
 public:
  void Init(double in_rate, double out_rate);
  void Push(const float* l, const float* r, int n);
  int Pull(float* l, float* r, int n);       // returns how many samples were ready
  int Ready() const;
  static const int kTaps = 32;
 private:
  static const int kPhases = 256;
  static const int kSize = 4096;             // power of two
  std::vector<float> table_;
  float l_[kSize], r_[kSize];
  double step_, position_;                   // position of the next output, in input samples
  long long written_, base_;
  bool copy_;
};

}  // namespace xxl
