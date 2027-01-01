#include "core/resampler.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

void Resampler::Init(double in_rate, double out_rate) {
  step_ = in_rate / out_rate;
  copy_ = fabs(step_ - 1.0) < 1e-9;
  const double cutoff = std::min(1.0, out_rate / in_rate) * (copy_ ? 1.0 : .92);
  table_.assign((kPhases + 1) * kTaps, 0.0f);
  for (int p = 0; p <= kPhases; ++p) {
    double sum = 0, row[kTaps];
    for (int t = 0; t < kTaps; ++t) {
      const double x = t - kTaps / 2 + 1 - double(p) / kPhases, a = M_PI * x * cutoff;
      const double w = x / (kTaps / 2), c = 0.42 + 0.5 * cos(M_PI * w) + 0.08 * cos(2 * M_PI * w);
      row[t] = (fabs(a) < 1e-9 ? 1.0 : sin(a) / a) * (fabs(w) < 1 ? c : 0);
      sum += row[t];
    }
    for (int t = 0; t < kTaps; ++t) table_[p * kTaps + t] = float(row[t] / sum);
  }
  memset(l_, 0, sizeof(l_)); memset(r_, 0, sizeof(r_));
  written_ = kTaps / 2 - 1; base_ = kTaps / 2 - 1; position_ = 0;
}

void Resampler::Push(const float* l, const float* r, int n) {
  for (int i = 0; i < n; ++i, ++written_) { l_[written_ & (kSize - 1)] = l[i]; r_[written_ & (kSize - 1)] = r[i]; }
}

int Resampler::Ready() const {
  const double left = double(written_ - base_ - kTaps / 2 + (copy_ ? kTaps / 2 : 0)) - position_;
  return left <= 0 ? 0 : int(ceil(left / step_ - 1e-9));
}

int Resampler::Pull(float* l, float* r, int n) {
  n = std::min(n, Ready());
  for (int i = 0; i < n; ++i) {
    const int whole = int(position_);
    const long long c = base_ + whole;
    if (copy_) {
      l[i] = l_[c & (kSize - 1)]; r[i] = r_[c & (kSize - 1)];
    } else {
      const double f = (position_ - whole) * kPhases;
      const int p = std::min(int(f), kPhases - 1);
      const float m = float(f - p);
      const float* a = &table_[p * kTaps]; const float* b = a + kTaps;
      float x = 0, y = 0;
      for (int t = 0; t < kTaps; ++t) {
        const float h = a[t] + m * (b[t] - a[t]);
        const int k = int((c + t - kTaps / 2 + 1) & (kSize - 1));
        x += h * l_[k]; y += h * r_[k];
      }
      l[i] = x; r[i] = y;
    }
    position_ += step_;
  }
  const int whole = int(position_);
  base_ += whole; position_ -= whole;
  return n;
}

}  // namespace xxl
