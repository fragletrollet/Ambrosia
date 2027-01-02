#include "core/banks.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "plaits/resources.h"

namespace xxl {

using namespace wave;

const int kHarmonics = 127;
struct Partials { double a[kHarmonics + 1]; };                  // the loudness of each harmonic. Each starts at the same place in all waves, so neighbours never cancel

static double Turn(double x) { return sin(2 * M_PI * x); }
static const double* Table() {                                  // Turn for every 256th of a period
  static const std::vector<double> t = [] { std::vector<double> v(kRaw); for (int n = 0; n < kRaw; ++n) v[n] = Turn(double(n) / kRaw); return v; }();
  return t.data();
}
// As loud as the others, unless that would clip.
static void Put(const double* y, int16_t* out) {
  double mean = 0, peak = 1e-9, power = 1e-9;
  for (int n = 0; n < kRaw; ++n) mean += y[n] / kRaw;
  for (int n = 0; n < kRaw; ++n) { peak = std::max(peak, fabs(y[n] - mean)); power += (y[n] - mean) * (y[n] - mean) / kRaw; }
  const double gain = std::min(32000 / peak, 13000 / sqrt(power));
  for (int n = 0; n < kRaw; ++n) out[n] = int16_t(lrint((y[n] - mean) * gain));
}
static void Put(const Partials& p, int16_t* out, int spread = 0) {       // spread: starts the harmonics apart, for lower peaks
  const double* const turn = Table();
  double y[kRaw] = {};
  for (int h = 1; h <= kHarmonics; ++h) if (p.a[h] != 0) for (int n = 0; n < kRaw; ++n) y[n] += p.a[h] * turn[(h * n + spread * h * h) & (kRaw - 1)];
  Put(y, out);
}

// Plaits keeps the running sum of 192 waves of 128 samples. Here they are taken back, and get twice as many samples.
static void Plaits(int bank, int16_t* raw) {
  const int kSize = 128, kQuarter = kRaw / 4, kMask = kRaw - 1;
  const double* const turn = Table();
  for (int w = 0; w < kWaves; ++w) {
    const int16_t* sum = plaits::wav_integrated_waves + (bank * kWaves + w) * (kSize + 4);
    double y[kRaw] = {};
    for (int h = 1; h < kSize / 2; ++h) {
      double a = 0, b = 0;
      for (int n = 0; n < kSize; ++n) { const double d = sum[n + 1] - sum[n]; const int t = 2 * h * n; a += d * turn[(t + kQuarter) & kMask]; b += d * turn[t & kMask]; }
      for (int n = 0; n < kRaw; ++n) { const int t = h * n; y[n] += (a * turn[(t + kQuarter) & kMask] + b * turn[t & kMask]) * 2 / kSize; }
    }
    double peak = 0; for (double v : y) peak = std::max(peak, fabs(v));
    const double gain = std::min(32.0, 32700 / peak);           // 32: as loud as in Plaits
    for (int n = 0; n < kRaw; ++n) raw[w * kRaw + n] = int16_t(lrint(y[n] * gain));
  }
}

// TIMBRE: brighter. MORPH: from a square to a thin pulse.
static void Pulse(double x, double y, int16_t* out) {
  Partials p = {};
  const double edge = 1.3 * pow(100, x), width = .5 - .42 * y;
  for (int h = 1; h <= kHarmonics; ++h) p.a[h] = fabs(sin(M_PI * h * width)) / h / (1 + pow(h / edge, 4));
  Put(p, out);
}
// TIMBRE: U O A E I. MORPH: from a large throat to a small one.
static void Vowel(double x, double y, int16_t* out) {
  static const double formant[5][3] = { { 325, 700, 2530 }, { 450, 800, 2830 }, { 700, 1150, 2800 }, { 530, 1840, 2480 }, { 290, 2250, 3000 } };
  static const double level[3] = { 1, .5, .25 };
  Partials p = {};
  const double at = x * 4; const int k = std::min(3, int(at));
  for (int h = 1; h <= kHarmonics; ++h) {
    p.a[h] = .03 / h;
    for (int i = 0; i < 3; ++i) {
      const double centre = formant[k][i] * pow(formant[k + 1][i] / formant[k][i], at - k) / 110 * pow(2, y - .3), wide = .9 + .09 * centre, d = (h - centre) / wide;
      p.a[h] += level[i] * exp(-.5 * d * d);
    }
  }
  Put(p, out, 5);
}
// TIMBRE: draws the bars out one after another. MORPH: from octaves to fifths and thirds.
static void Organ(double x, double y, int16_t* out) {
  static const int even[8] = { 1, 2, 4, 8, 16, 32, 64, 96 }, odd[8] = { 1, 3, 2, 6, 5, 9, 12, 15 };
  Partials p = {};
  for (int i = 0; i < 8; ++i) {
    const double out_ = std::max(0.0, std::min(1.0, x * 7.0 - i + 1)) * pow(.75, i);
    p.a[even[i]] += out_ * (1 - y); p.a[odd[i]] += out_ * y;
  }
  Put(p, out);
}
// TIMBRE: a second oscillator, synced to the first, goes up by three octaves. MORPH: it goes from a sine to a bright wave.
static void Sync(double x, double y, int16_t* out) {
  const double ratio = pow(2, 3 * x);
  double a[kRaw] = {};
  for (int n = 0; n < kRaw; ++n) {
    const double t = double(n) / kRaw;
    for (int h = 1; h <= 8; ++h) a[n] += Turn(h * t * ratio) / h * (h == 1 ? 1 : y);
    a[n] *= 1 - t;                                // no step where it starts again
  }
  Put(a, out);
}
// TIMBRE: more. MORPH: a modulator at 1 to 8 times the pitch.
static void Fm(double x, double y, int16_t* out) {
  const int ratio = 1 + int(lrint(7 * y));
  double a[kRaw];
  for (int n = 0; n < kRaw; ++n) { const double t = double(n) / kRaw; a[n] = Turn(t + .9 * x * x * Turn(ratio * t)); }
  Put(a, out);
}

struct BuiltIn { const char* name; int plaits; void (*make)(double x, double y, int16_t* out); };
static const BuiltIn kBuiltIn[WaveSet::kMax] = {
  { "FACTORY 1", 0, nullptr }, { "FACTORY 2", 1, nullptr }, { "FACTORY 3", 2, nullptr },
  { "PULSE", 0, Pulse }, { "VOWELS", 0, Vowel }, { "ORGAN", 0, Organ }, { "SYNC", 0, Sync }, { "FM", 0, Fm },
};

const char* BankName(int place) { return kBuiltIn[place].name; }
void MakeBank(int place, int16_t* raw) {
  const BuiltIn& b = kBuiltIn[place];
  if (!b.make) { Plaits(b.plaits, raw); return; }
  for (int w = 0; w < kWaves; ++w) b.make(w % kSide / 7.0, w / kSide / 7.0, raw + w * kRaw);
}

static std::vector<int16_t> MakeAll() {
  Startup();
  std::vector<int16_t> raw(kFileSamples), all(WaveSet::kMax * kBankSize);
  for (int i = 0; i < WaveSet::kMax; ++i) { MakeBank(i, raw.data()); Expand(raw.data(), all.data() + i * kBankSize); }
  return all;
}
const int16_t* ReadyBank(int place) {
  static const std::vector<int16_t> all = MakeAll();            // once, also if two instances start together
  return all.data() + place * kBankSize;
}
WaveSet ReadyBanks() {
  WaveSet s; s.count = WaveSet::kMax;
  for (int i = 0; i < s.count; ++i) s.bank[i] = ReadyBank(i);
  return s;
}

}  // namespace xxl
