// The reader of recordings: nothing but the tone at any speed, and the built-in recordings come out of their packing whole.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "core/reader.h"
#include "core/recordings.h"
using namespace xxl;

static int bad = 0;
static void Check(const char* what, bool ok, double a, double b = 0) { printf("%s %s: %.4f %.3f\n", ok ? "ok  " : "FAIL", what, a, b); bad += !ok; }

// A tone of hz read at `step`: the level of the tone, and of all that is not the tone, in dB.
static void Tone(double hz, double step, double* level, double* rest) {
  const int n = 24000, length = int(n * step) + 20000; std::vector<int16_t> x(length);
  uint32_t s = 1; const auto r = [&] { s = s * 1664525u + 1013904223u; return s / 4294967296.0 - .5; };
  for (int i = 0; i < length; ++i) x[i] = int16_t(lrint(26000 * sin(2 * M_PI * hz * i / 48000) + r() + r()));
  Recording rec = { x.data(), length, {} }; const std::vector<int16_t> small = Smaller(x.data(), length, false); Point(&rec, small);
  const double w = 2 * M_PI * hz * step / 48000; double a = 0, b = 0, all = 0, in = 0; std::vector<double> y(n);
  for (int i = 0; i < n; ++i) y[i] = ReadAt(rec, 8192.37 + i * step, step, false) * 32768 / 26000;
  const double from = 2 * M_PI * hz * 8192.37 / 48000;
  const auto h = [&](int i) { return 1 - cos(2 * M_PI * (i + .5) / n); };
  if (hz * step < 24000) for (int i = 0; i < n; ++i) { a += 2 * h(i) * y[i] * sin(from + w * i) / n; b += 2 * h(i) * y[i] * cos(from + w * i) / n; }
  for (int i = 0; i < n; ++i) { const double e = y[i] - a * sin(from + w * i) - b * cos(from + w * i); all += h(i) * e * e; in += h(i); }
  *level = 10 * log10(a * a + b * b + 1e-20); *rest = 10 * log10(2 * all / in + 1e-20);
}

int main() {
  ReaderStartup();
  double off = 0, most = -200, at = 0;
  for (double step : { 1 / 32.0, .25, .5, .794, .97, 1.0, 1.03, 1.3, 1.9, 2.0, 3.1, 4.0, 4.3, 7.0, 16.0, 31.0 }) for (double hz : { 60.0, 1000.0, 5000.0, 9000.0, 15000.0, 19500.0 }) {
    if (hz * step < 30) continue;      // less than a few periods: nothing to measure
    double level, rest; Tone(hz, step, &level, &rest);
    if (hz * step < 18500) off = std::max(off, fabs(level));
    if ((hz * step < 18500 || hz * step > 28500) && rest > most) { most = rest; at = step; }
  }
  Check("level of a tone up to 18.5 kHz, off by dB at most", off < .1, off);
  Check("all that is not the tone, dB at most, and at which speed", most < -85, most, at);

  std::vector<int16_t> loop(4800); for (int i = 0; i < 4800; ++i) loop[i] = int16_t(lrint(20000 * sin(2 * M_PI * i / 48)));
  const Recording r = { loop.data(), 4800, {} }; double seam = 0;
  for (double p = 4700; p < 4800; p += .37) seam = std::max(seam, fabs(ReadAt(r, p, .9, true) - 20000 / 32768.0 * sin(2 * M_PI * p / 48)));
  Check("across the end of a loop, off by", seam < 1e-3, seam);
  Check("one sample goes round, and none is silence", fabs(ReadAt({ loop.data() + 12, 1, {} }, .5, .5, true) - 20000 / 32768.0) < .01 && ReadAt({ loop.data(), 0, {} }, .5, .5, true) == 0, 0);

  const int all = kAllRecordings; int whole = 0;
  for (int i = 0; i < all; ++i) { const std::vector<int16_t> x = Unpack(i); double p = 0; for (int16_t v : x) p += double(v) * v; whole += int(x.size()) == RecordingLength(i) && p > 1e3 * x.size(); }
  Check("recordings that unpack", whole == all, whole);
  printf(bad ? "%d failures\n" : "all good\n", bad); return bad != 0;
}
