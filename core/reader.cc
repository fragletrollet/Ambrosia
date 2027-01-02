#include "core/reader.h"

#include <algorithm>
#include <cmath>

namespace xxl {

// A sinc in a Kaiser window, 24 zero crossings on each side, flat to 20.9 kHz and 95 dB down from 27.1. Playing faster needs it wider: a table for
// each eighth of an octave, up to two octaves. A row is the filter for one place between two samples, and what lies between two rows is
// drawn as a line, which is as exact as 16 bits.
enum { kHalf = 24, kRows = 256, kWidths = 17, kMost = 2 * 4 * kHalf + 8 };
struct Width { int reach, points, rows; std::vector<float> h; };      // points: 2 * reach, and zeros up to a multiple of eight
static Width widths[kWidths];
static double Bessel(double x) { double s = 1, t = 1; for (int i = 1; i < 40; ++i) { t *= x / (2 * i) * (x / (2 * i)); s += t; } return s; }
static bool Make() {
  const double beta = 9.4;
  for (int w = 0; w < kWidths; ++w) {
    Width& t = widths[w]; const double narrow = exp2(-w / 8.0);
    t.reach = int(ceil(kHalf / narrow)); t.points = (2 * t.reach + 7) / 8 * 8; t.rows = int(ceil(kRows * narrow));
    t.h.assign((t.rows + 1) * t.points, 0);
    for (int r = 0; r <= t.rows; ++r) {
      float* const h = &t.h[r * t.points]; double sum = 0;
      for (int i = 0; i < 2 * t.reach; ++i) {
        const double x = (i + 1 - t.reach - double(r) / t.rows) * narrow, u = x / kHalf;
        const double v = fabs(u) >= 1 ? 0 : (fabs(x) < 1e-9 ? 1 : sin(M_PI * x) / (M_PI * x)) * Bessel(beta * sqrt(1 - u * u)) / Bessel(beta);
        h[i] = float(v); sum += v;
      }
      for (int i = 0; i < 2 * t.reach; ++i) h[i] = float(h[i] / sum);
    }
  }
  return true;
}
void ReaderStartup() { static const bool made = Make(); (void)made; }

static inline const Width& For(double step) { return step <= 1 ? widths[0] : widths[std::min(int(kWidths) - 1, int(8 * log2f(float(step)) + .5f))]; }
template <class T> static inline float Sum(const Width& w, const T* x, float part) {
  const float p = part * w.rows; const int row = std::min(int(p), w.rows - 1); const float f = p - row;
  const float* const a = &w.h[row * w.points]; const float* const b = a + w.points;
  float sum = 0;
  for (int i = 0; i < w.points; ++i) sum += (a[i] + f * (b[i] - a[i])) * float(x[i]);
  return sum;
}
template <class T> static float Read(const T* x, int length, double at, double step, bool round) {
  const Width& w = For(step);
  const int whole = int(at), from = whole + 1 - w.reach; const float part = float(at - whole);
  if (from >= 0 && from + w.points <= length) return Sum(w, x + from, part);
  T near[kMost];
  for (int i = 0; i < w.points; ++i) {
    int k = from + i;
    if (round && (k < 0 || k >= length)) { k %= length; if (k < 0) k += length; }
    near[i] = k >= 0 && k < length ? x[k] : T(0);
  }
  return Sum(w, near, part);
}
float ReadAt(const Recording& r, double at, double step, bool round) {
  if (r.length <= 0) return 0;
  if (step == 1 && at == int(at)) return at < r.length ? r.data[int(at)] * (1 / 32768.0f) : 0;      // as recorded
  const int16_t* x = r.data; int length = r.length;
  for (int i = 0; i < kCopies && step > 4 && r.small[i]; ++i) { x = r.small[i]; length = (length + 3) / 4; at *= .25; step *= .25; }
  return Read(x, length, at, step, round) * (1 / 32768.0f);
}

std::vector<int16_t> Smaller(const int16_t* data, int length, bool round) {
  ReaderStartup();
  std::vector<int16_t> all; all.reserve(length / 3 + 8);
  std::vector<int16_t> from(data, data + length);
  for (int c = 0; c < kCopies && !from.empty(); ++c) {
    std::vector<int16_t> to((from.size() + 3) / 4);
    for (size_t i = 0; i < to.size(); ++i) to[i] = int16_t(lrintf(std::max(-32767.0f, std::min(32767.0f, Read(from.data(), int(from.size()), 4.0 * i, 4, round)))));
    all.insert(all.end(), to.begin(), to.end()); from.swap(to);
  }
  return all;
}
void Point(Recording* r, const std::vector<int16_t>& smaller) { r->small[0] = smaller.data(); r->small[1] = smaller.data() + (r->length + 3) / 4; if (smaller.empty()) r->small[0] = r->small[1] = nullptr; }

int To48k(const float* in, int length, double rate, int16_t* out, int room) {
  ReaderStartup();
  double step = rate / 48000;
  std::vector<float> smaller;
  const int n = int(std::min(double(room), ceil(length / step)));
  while (step > 4) {      // 192 kHz and more
    std::vector<float> half((length + 1) / 2);
    for (size_t i = 0; i < half.size(); ++i) half[i] = Read(in, length, 2.0 * i, 2, false);
    smaller.swap(half); in = smaller.data(); length = int(smaller.size()); step /= 2;
  }
  for (int i = 0; i < n; ++i) {
    const double at = i * step;
    const float v = step == 1 ? in[i] : at < length ? Read(in, length, at, step, false) : 0;
    out[i] = int16_t(lrintf(std::max(-1.0f, std::min(1.0f, v)) * 32767));
  }
  return n;
}

}  // namespace xxl
