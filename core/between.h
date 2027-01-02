// Reading between two samples with a windowed sinc of 16 points, as core/rewind.cc does it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace xxl {

struct Between {
  static const int kTaps = 16, kPhases = 128;
  float c[kPhases + 1][kTaps];
  static float Bessel(float x) { float s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0f * k * k); s += t; } return s; }
  void Init() {
    for (int p = 0; p <= kPhases; ++p) {
      float sum = 0;
      for (int i = 0; i < kTaps; ++i) {
        const float x = i - (kTaps / 2 - 1) - float(p) / kPhases, u = x / (kTaps / 2), w = u * u < 1 ? Bessel(7 * sqrtf(1 - u * u)) : 0;
        sum += c[p][i] = w * (fabsf(x) < 1e-6f ? 1 : sinf(3.14159265f * x) / (3.14159265f * x));
      }
      for (int i = 0; i < kTaps; ++i) c[p][i] /= sum;
    }
  }
  // Higher places are older.
  float Read(const float* b, uint32_t i, uint32_t mask, float f) const {
    const float q = f * kPhases; const int p = std::min(kPhases - 1, int(q)); const float m = q - p;
    const float* u = c[p]; const float* v = c[p + 1];
    const uint32_t first = (i - (kTaps / 2 - 1)) & mask; float y = 0;
    if (first + kTaps <= mask + 1) for (int k = 0; k < kTaps; ++k) y += b[first + k] * (u[k] + m * (v[k] - u[k]));
    else for (int k = 0; k < kTaps; ++k) y += b[(first + k) & mask] * (u[k] + m * (v[k] - u[k]));
    return y;
  }
};

}  // namespace xxl
