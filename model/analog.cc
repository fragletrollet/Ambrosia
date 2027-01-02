#include "model/analog.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "model/fold_table.h"

namespace xxl {

static inline float Table(const float* t, float x) {   // odd curve, 0..1 of converter full scale
  const float a = std::min(fabsf(x), .9999f) * 512.0f;
  const int i = int(a);
  const float y = t[i] + (t[i + 1] - t[i]) * (a - i);
  return x < 0 ? -y : y;
}

void AnalogVoice::Init() {
  up_.Init(); up_post_.Init(); down_.Init();
  gain_ = fold_ = 0; g_ = .1f; k_ = 1; lp_ = 1; bp_ = hp_ = dry_ = 0; left_ = right_ = 0;
  s1_ = s2_ = ac_x_ = ac_y_ = shape_z_ = 0;
  first_ = true;
}

inline float AnalogVoice::Shape(float x) const {
  x *= gain_;
  return Table(kDry, x) + fold_ * Table(kFolded, x);
}

// Twice, so that without DRY MIX the compiler makes what it made before there was one, to the last bit.
void AnalogVoice::Process(const ToAnalog& in, float* left, float* right) {
  if (first_) dry_ = in.dry;
  if (in.dry > 0 || dry_ > 0) Run<true>(in, left, right); else Run<false>(in, left, right);
}

template <bool mix> void AnalogVoice::Run(const ToAnalog& in, float* left, float* right) {
  float x0[kBlock], x1[kBlock], m0[kBlock], m1[kBlock];
  up_.Process(in.audio, x0, x1);
  up_post_.Process(in.post, m0, m1);

  // Drive: from 20 dB below fully open. The circuit is clean up to about -12 dB.
  const float gain = powf(10.0f, (in.drive - 1.0f));
  const float fc = std::min(in.cutoff, 24114.0f);       // 24 kHz with 0 V at the control input
  const float g = tanf(3.14159265f * fc / (2.0f * kRate));
  // Damping against control voltage, fitted to the simulated card (self-oscillation at the end).
  const float v = in.resonance * 1.15f;
  const float k = 1.96f * exp2f(-5.4f * v) - .04f;
  // Morph as on the card: two crossfades.
  const float a = std::min(in.mode * 2.0f, 1.0f), b = std::max(in.mode * 2.0f - 1.0f, 0.0f);
  const float lp = 1.0f - a, bp = a - b, hp = b;
  if (first_) { gain_ = gain; fold_ = in.fold; g_ = g; k_ = k; lp_ = lp; bp_ = bp; hp_ = hp; first_ = false; }
  const float n = 1.0f / kBlock;
  const float dg = (g - g_) * n, dk = (k - k_) * n, dgain = (gain - gain_) * n, dfold = (in.fold - fold_) * n;
  const float dl = (lp - lp_) * n, db = (bp - bp_) * n, dh = (hp - hp_) * n;
  const float dd = mix ? (in.dry - dry_) * n : 0;
  const float d_left = (in.left - left_) * n, d_right = (in.right - right_) * n;

  float* even = down_.even();
  float* odd = down_.odd();
  for (int i = 0; i < kBlock; ++i) {
    gain_ += dgain; fold_ += dfold; g_ += dg; k_ += dk; lp_ += dl; bp_ += db; hp_ += dh;
    if constexpr (mix) dry_ += dd;
    for (int o = 0; o < 2; ++o) {
      float x = Shape(o ? x1[i] : x0[i]);
      // Coupling capacitor, about 5 Hz.
      const float y = x - ac_x_ + .99967f * ac_y_; ac_x_ = x; ac_y_ = y;
      // Two integrators; the diodes add damping when the band-pass swings above about 6 V.
      const float over = std::max(fabsf(s1_) - 6.0f, 0.0f);
      const float kk = k_ + .05f * over * over;
      const float h = (y - (g_ + kk) * s1_ - s2_) / (1.0f + g_ * (g_ + kk));
      const float v1 = g_ * h; const float bnd = v1 + s1_; s1_ = bnd + v1;
      const float v2 = g_ * bnd; const float low = v2 + s2_; s2_ = low + v2;
      float f = lp_ * low + bp_ * bnd + hp_ * h;
      f = f > 10.2f ? 10.2f : f < -10.2f ? -10.2f : f;        // op-amp rails at 11.7 V supply
      // DRY MIX: the input of the filter through the all-pass that the three outputs make, y - 2 k bnd. See core/dry_mix.h.
      if constexpr (mix) { f += dry_ * (y - 2 * kk * bnd - f); f = f > 10.2f ? 10.2f : f < -10.2f ? -10.2f : f; }
      f *= o ? m1[i] : m0[i];
      (o ? odd : even)[i] = f;
    }
  }
  if (mix) dry_ = in.dry;
  float y[kBlock];
  down_.Process(y);
  s1_ += 1e-15f;
  for (int i = 0; i < kBlock; ++i) {
    left_ += d_left; right_ += d_right;
    left[i] = y[i] * left_ * (1.0f / 5.8f);
    right[i] = y[i] * right_ * (1.0f / 5.8f);
  }
}

void OutputEq::Init(float rate) {
  rate_ = rate; mix_ = 1; first_ = true;
  memset(z_, 0, sizeof(z_)); memset(value_, 0, sizeof(value_));
}

void OutputEq::Process(const float* p, float* l, float* r, int size) {
  for (int i = 0; i < 10; ++i) value_[i] += (first_ ? 1.0f : .02f) * (p[EQ_LOW + i] - value_[i]);
  first_ = false;
  mix_ += .05f * ((p[EQ_ON] > .5f ? 1.0f : 0.0f) - mix_);
  float dry[2][64];
  std::copy(l, l + size, dry[0]); std::copy(r, r + size, dry[1]);
  for (int b = 0; b < 4; ++b) {
    const float db = value_[b] * 15.0f, a = powf(10.0f, db / 40.0f);
    const float q = b == 1 ? EqQ(value_[8]) : b == 2 ? EqQ(value_[9]) : .5f;   // Shelves' shelves are gentle
    float g = tanf(3.14159265f * std::min(EqHz(b, value_[4 + b]), rate_ * .45f) / rate_);
    const float k = b == 0 || b == 3 ? 1.0f / q : 1.0f / (q * (db >= 0 ? 1.0f : a * a));
    if (b == 0) g /= sqrtf(a);
    if (b == 3) g *= sqrtf(a);
    // Bells follow the circuit: a cut is the mirror image of a boost.
    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    for (int c = 0; c < 2; ++c) {
      float* x = c ? r : l;
      float s1 = z_[b][c][0], s2 = z_[b][c][1];
      for (int i = 0; i < size; ++i) {
        const float in = x[i], v3 = in - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
        x[i] = b == 0 ? in + k * (a - 1) * v1 + (a * a - 1) * v2
             : b == 3 ? a * a * in + k * (1 - a) * a * v1 + (1 - a * a) * v2
             : in + k * (a * a - 1) * v1;
      }
      z_[b][c][0] = s1; z_[b][c][1] = s2;
    }
  }
  for (int i = 0; i < size; ++i) {
    l[i] = dry[0][i] + mix_ * (l[i] - dry[0][i]);
    r[i] = dry[1][i] + mix_ * (r[i] - dry[1][i]);
  }
}

}  // namespace xxl
