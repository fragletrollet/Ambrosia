#include "core/spectral_filter.h"

#include <algorithm>
#include <cmath>
#include <cstring>


namespace xxl {

static const float kPi = 3.14159265f, kSpace = .24f, kLowest = 4.9069f;      // in octaves, and log2 of 30 Hz
enum { kBells = 40, kTaps = 9 };      // taps: how far a bell reaches into its neighbours
static inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// For the 40 bells together to go through the curve that is asked for, each has to be a little more or less than the curve: kFit, from a system of equations.
static struct Bells {
  float at[20][kBells], g[kBells], fit[kBells][kTaps];
  Bells() {
    for (int b = 0; b < kBells; ++b) { g[b] = float(tan(M_PI * exp2(kLowest + kSpace * b) / 48000)); for (int m = 0; m < 20; ++m) at[m][b] = cosf(kPi * (m + 1) * b / (kBells - 1)); }
    static double a[kBells][2 * kBells];
    for (int b = 0; b < kBells; ++b) for (int k = 0; k < kBells; ++k) {      // dB at the middle of b from a bell of 10 dB at k
      const double w = g[b] / g[k], top = pow(10, .25), q = 1 / kWide, u = 1 - w * w;
      a[b][k] = log10((u * u + w * w * q * q * top * top) / (u * u + w * w * q * q / (top * top)));
      a[b][k + kBells] = b == k;
    }
    for (int i = 0; i < kBells; ++i) {      // the largest first is not needed: the middle one is always the largest
      const double p = 1 / a[i][i]; for (int k = 0; k < 2 * kBells; ++k) a[i][k] *= p;
      for (int j = 0; j < kBells; ++j) if (j != i) { const double f = a[j][i]; for (int k = 0; k < 2 * kBells; ++k) a[j][k] -= f * a[i][k]; }
    }
    for (int b = 0; b < kBells; ++b) for (int t = 0; t < kTaps; ++t) { const int k = b + t - kTaps / 2; fit[b][t] = k < 0 || k >= kBells ? 0 : float(a[b][k + kBells]); }
  }
  static constexpr double kWide = 3.2;      // Q
} const kBell;

float SpectralHz(float cutoff) { return 40 * exp2f(8.9657843f * cutoff); }

void SpectralFilter::Init(uint32_t seed) {
  memset(static_cast<void*>(this), 0, sizeof(*this));
  seed_ = seed; loud_ = 1; fresh_ = true;
  for (int m = 0; m < 7; ++m) speed_[m] = .25f * Noise();
}

void SpectralFilter::Start() {
  memset(&x_, 0, sizeof(x_)); memset(&low_, 0, sizeof(low_)); memset(&band_, 0, sizeof(band_)); memset(pole_, 0, sizeof(pole_));
  fresh_ = true;
}

void SpectralFilter::Strike(float velocity) {
  const float place = .35f + .15f * Noise(), size = .54f * velocity;
  for (int m = 0; m < kModes; ++m) { const float q = (m + 1) * (1.0f / 9); speed_[m] += size * cosf(kPi * (m + 1) * place) * expf(-q * q); }
}

// Dispersion as in deep water: a mode of half the length is 1.41 times as fast. The ends reflect. See Shoal::Water.
void SpectralFilter::Surface(float rate) {
  const float tick = kTicks * .25f, speed = .5f * exp2f(3.0f * rate) * tick, loss = .00035f * speed;      // tick: in ms
  for (int m = 0; m < kModes; ++m) {
    const float w = .0063f * speed * sqrtf(float(m + 1));
    if (m < 7 && ((tick_ / kTicks + m * 37) & (1024 / kTicks - 1)) == 0) speed_[m] += .15f * Noise() / (1 + .3f * m);
    place_[m] += w * speed_[m];
    speed_[m] = (speed_[m] - w * place_[m]) * (1 - loss * (1 + .35f * m));
  }
}

void SpectralFilter::Look(float am, float keep, float cut, int n) {
  float h[kBells + kTaps - 1] = { 0 }; float* const at = h + kTaps / 2;
  for (int m = 0; m < kModes; ++m) { const float a = 2.2f * place_[m]; const float* q = kBell.at[m]; for (int b = 0; b < kBands; ++b) at[b] += a * q[b]; }
  for (int b = 0; b < kBands; ++b) {
    const float x = kLowest + kSpace * b, s = at[b] / (1 + .55f * fabsf(at[b])), up = Clamp((x - keep) * .5f, 0, 1), d = x - cut + .15f, bell = 1 / (1 + 6 * d * d);
    at[b] = am * (.35f + .65f * up) * s * (s > 0 ? 11.0f : 38.0f) + 3 * through_ * bell * bell;      // dB, with the broad 3 dB below the low-pass
  }
  const float part = 1.0f / (kTicks * n);
  for (int b = 0; b < kBands; ++b) {
    float db = 0; for (int t = 0; t < kTaps; ++t) db += kBell.fit[b][t] * h[b + t];
    db = Clamp(db, -60, 30);
    const float top = exp2f(.083048202f * db), k = float(1 / Bells::kWide) / top, g = kBell.g[b];
    const float a = 1 / (1 + g * (g + k)), m = k * (top * top - 1);
    if (fresh_) { to_a_.v[b] = a; to_m_.v[b] = m; }
    a_.v[b] = to_a_.v[b]; m_.v[b] = to_m_.v[b]; to_a_.v[b] = a; to_m_.v[b] = m;
    da_.v[b] = (a - a_.v[b]) * part; dm_.v[b] = (m - m_.v[b]) * part;
  }
}

void SpectralFilter::Process(const float* in, float* out, float cutoff, float am, float rate, float keep, int n) {
  const float octave = 5.3219281f + 8.9657843f * cutoff;
  const float through = Clamp((1 - cutoff) * 25, 0, 1);      // 1: all of it goes through the low-pass
  if (!(tick_ & (kTicks - 1)) || fresh_) { Surface(rate); Look(am, log2f(keep), octave, n); }
  ++tick_;
  float y[32], power = 0, was = 0;
#ifdef __ARM_ARCH_7EM__
  // A small processor: one bell after the other, each in registers, and no delay.
  memcpy(y, in, n * sizeof(float));
  for (int b = 0; b < kBands; ++b) {
    const float g = kBell.g[b], da = da_.v[b], dm = dm_.v[b];
    float a = a_.v[b], m = m_.v[b], low = low_.v[b], band = band_.v[b];
    for (int i = 0; i < n; ++i) {
      const float x = y[i], v = a * (band + g * (x - low)), w = low + g * v;
      band = 2 * v - band; low = 2 * w - low; y[i] = x + m * v; a += da; m += dm;
    }
    a_.v[b] = a; m_.v[b] = m; low_.v[b] = low; band_.v[b] = band;
  }
#else
  // Each bell takes what the one below it gave a sample ago, so that all of them can be worked out at the same time.
  for (int i = 0; i < n; ++i) {
    for (int b = kBands - 1; b > 0; --b) x_.v[b] = x_.v[b - 1];
    x_.v[0] = in[i];
    for (int b = 0; b < kBands; ++b) {
      const float g = kBell.g[b], a = a_.v[b], x = x_.v[b], v = a * (band_.v[b] + g * (x - low_.v[b])), l = low_.v[b] + g * v;
      band_.v[b] = 2 * v - band_.v[b]; low_.v[b] = 2 * l - low_.v[b];
      x_.v[b] = x + m_.v[b] * v; a_.v[b] = a + da_.v[b]; m_.v[b] += dm_.v[b];
    }
    y[i] = x_.v[kBands - 1];
  }
#endif
  // 8 poles at 48 dB per octave. Two of them ring less than in a Butterworth filter, which makes the knee round.
  static const float kDamp[kPoles] = { 1.96157056f, 1.66293922f, 1.11114047f, .58f };
  const float to = tanf(kPi * std::min(exp2f(octave), 22500.0f) / 48000); if (fresh_) { g_ = to; through_ = through; }
  const float dg = (to - g_) / n, dt = (through - through_) / n;
  for (int i = 0; i < n; ++i) {
    g_ += dg; through_ += dt; const float g = g_; float x = y[i];
    for (int p = 0; p < kPoles; ++p) {
      const float a = 1 / (1 + g * (g + kDamp[p])), v = a * (pole_[p][0] + g * (x - pole_[p][1])), l = pole_[p][1] + g * v;
      pole_[p][0] = 2 * v - pole_[p][0]; pole_[p][1] = x = 2 * l - pole_[p][1]; x = l;
    }
    out[i] = y[i] + through_ * (x - y[i]);
    was += in[i] * in[i]; power += out[i] * out[i];
  }
  fresh_ = false;
  // Crests can add up: at most 1.5 dB louder than what came in.
  in_ += .00144f * (was - in_); out_ += .00144f * (power - out_);
  const float goal = out_ > 1.41f * in_ && in_ > 1e-5f ? std::max(sqrtf(1.41f * in_ / out_), .2f) : 1.0f, loud = loud_;
  loud_ += (goal < loud_ ? .02f : .004f) * (goal - loud_);
  for (int i = 0; i < n; ++i) out[i] *= loud + (loud_ - loud) * (i + 1) / n;
}

}  // namespace xxl
