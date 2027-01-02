#include "core/flac.h"

namespace xxl {

namespace {
struct Bits {
  const unsigned char* p; uint64_t size, at; bool over;      // at: in bits
  uint32_t Get(int n) { uint32_t v = 0; while (n > 0) { if (at >= 8 * size) { over = true; return 0; } const int left = 8 - int(at & 7), take = n < left ? n : left; v = v << take | ((p[at >> 3] >> (left - take)) & ((1 << take) - 1)); at += take; n -= take; } return v; }
  int32_t Signed(int n) { if (!n) return 0; const uint32_t v = Get(n); return int32_t(v << (32 - n)) >> (32 - n); }
  int Zeros() { int n = 0; while (!over && !Get(1)) ++n; return n; }
};
bool Rest(Bits* b, int32_t* x, int n, int order) {      // what the prediction left over, in numbers that are short when they are small
  const int method = b->Get(2); if (method > 1) return false;
  const int parts = 1 << b->Get(4), wide = method ? 5 : 4; int i = order;
  for (int p = 0; p < parts; ++p) {
    const int end = n / parts * (p + 1), k = b->Get(wide);
    if (end < i || end > n) return false;
    if (k == (1 << wide) - 1) { const int raw = b->Get(5); for (; i < end; ++i) x[i] = b->Signed(raw); }
    else for (; i < end; ++i) { const uint32_t high = b->Zeros(), v = high << k | b->Get(k); x[i] = int32_t(v >> 1) ^ -int32_t(v & 1); }
    if (b->over) return false;
  }
  return i == n;
}
bool Channel(Bits* b, int32_t* x, int n) {
  if (b->Get(1)) return false;
  const int type = b->Get(6), waste = b->Get(1) ? b->Zeros() + 1 : 0, bits = 16 - waste;
  if (bits < 1) return false;
  if (type == 0) { const int32_t v = b->Signed(bits); for (int i = 0; i < n; ++i) x[i] = v; }
  else if (type == 1) for (int i = 0; i < n; ++i) x[i] = b->Signed(bits);
  else if (type >= 8 && type <= 12) {
    static const int fixed[5][4] = { { 0 }, { 1 }, { 2, -1 }, { 3, -3, 1 }, { 4, -6, 4, -1 } };
    const int order = type - 8; if (order > n) return false;
    for (int i = 0; i < order; ++i) x[i] = b->Signed(bits);
    if (!Rest(b, x, n, order)) return false;
    for (int i = order; i < n; ++i) { int64_t s = 0; for (int k = 0; k < order; ++k) s += int64_t(fixed[order][k]) * x[i - 1 - k]; x[i] += int32_t(s); }
  } else if (type >= 32) {
    const int order = type - 31; int32_t c[32]; if (order > n) return false;
    for (int i = 0; i < order; ++i) x[i] = b->Signed(bits);
    const int exact = b->Get(4) + 1, shift = b->Signed(5); if (exact > 15 || shift < 0) return false;
    for (int i = 0; i < order; ++i) c[i] = b->Signed(exact);
    if (!Rest(b, x, n, order)) return false;
    for (int i = order; i < n; ++i) { int64_t s = 0; for (int k = 0; k < order; ++k) s += int64_t(c[k]) * x[i - 1 - k]; x[i] += int32_t(s >> shift); }
  } else return false;
  if (waste) for (int i = 0; i < n; ++i) x[i] *= 1 << waste;
  return !b->over;
}
}  // namespace

std::vector<int16_t> UnpackFlac(const unsigned char* data, unsigned size) {
  const std::vector<int16_t> none;
  Bits b = { data, size, 0, false };
  if (b.Get(32) != 0x664c6143) return none;      // fLaC
  uint64_t total = 0;
  for (bool last = false, first = true; !last; first = false) {
    last = b.Get(1); const int type = b.Get(7); const uint32_t length = b.Get(24); const uint64_t body = b.at;
    if (first) { if (type) return none; b.at += 32 + 48 + 20; if (b.Get(3) != 0 || b.Get(5) != 15) return none; b.Get(4); total = b.Get(32); }
    b.at = body + 8 * uint64_t(length);
    if (b.over || b.at > 8 * uint64_t(size)) return none;
  }
  if (!total || total > (1u << 28)) return none;
  std::vector<int16_t> out; out.reserve(total); std::vector<int32_t> x;
  while (out.size() < total) {
    if (b.Get(14) != 0x3ffe) return none;
    b.Get(2); const int block = b.Get(4), rate = b.Get(4); if (b.Get(4)) return none; b.Get(4);      // one channel
    const uint32_t lead = b.Get(8); for (uint32_t m = 0x80, k = 0; lead & m && k < 7; m >>= 1, ++k) if (k) b.Get(8);      // the number of the frame
    const int n = block == 1 ? 192 : block < 6 && block ? 576 << (block - 2) : block == 6 ? b.Get(8) + 1 : block == 7 ? b.Get(16) + 1 : block ? 256 << (block - 8) : 0;
    if (rate == 12) b.Get(8); else if (rate == 13 || rate == 14) b.Get(16);
    b.Get(8);
    if (!n) return none;
    x.assign(n, 0);
    if (!Channel(&b, x.data(), n)) return none;
    b.at = (b.at + 7) / 8 * 8; b.Get(16);
    for (int i = 0; i < n && out.size() < total; ++i) out.push_back(int16_t(x[i]));
  }
  return b.over ? none : out;
}

}  // namespace xxl
