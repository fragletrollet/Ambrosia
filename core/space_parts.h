// What the large rooms are made of. For core/space.cc (VOID, FOSSIL, GONG) and core/lush.cc (VELVET, DAWN, UNDERTOW, WILT) only.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace xxl {

static const float kFs = 48000.0f, kPi = 3.14159265f;
static inline float Db(float d) { return powf(10.0f, d * .05f); }
static inline float Clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

namespace {
struct Shelf {                                       // 6 dB per octave, half of the decibels at f
  float b0, b1, a1, z;
  void Set(float f, float db, bool high) {
    const float t = tanf(kPi * f / kFs), g = powf(10, db / 40);
    if (high) { const float a = 1 + g * t; b0 = (g * g + g * t) / a; b1 = (g * t - g * g) / a; a1 = (g * t - 1) / a; }
    else { const float a = 1 + t / g; b0 = (1 + g * t) / a; b1 = (g * t - 1) / a; a1 = (t / g - 1) / a; }
  }
  float Process(float x) { const float y = b0 * x + z; z = b1 * x - a1 * y; return y; }
};

struct Drift {                                       // slow random movement between -1 and 1
  uint32_t seed; float from, to, at, step;
  void Init(uint32_t s, float hz) { seed = s; from = to = 0; at = 1; step = hz * 2 * 12 / kFs; }
  float Next() {
    at += step;
    if (at >= 1) { at -= 1; from = to; seed = seed * 1664525u + 1013904223u; to = float(int32_t(seed)) / 2147483648.0f; }
    return from + (to - from) * at * at * (3 - 2 * at);
  }
};

// Written downwards: higher places are older. What is older than `age` was never written since the last start and reads as
// silence. So starting again costs nothing, however large the memory is.
template<int N> struct Line {
  float b[N];
  void Push(uint32_t w, float x) { b[w & (N - 1)] = x; }
  float At(uint32_t w, uint32_t age, uint32_t d) const { return d < age ? b[(w + d) & (N - 1)] : 0; }
  float Between(uint32_t w, uint32_t age, float d) const {
    const uint32_t i = uint32_t(d); const float f = d - i;
    if (i + 2 >= age) return 0;
    const float y0 = b[(w + i - 1) & (N - 1)], y1 = b[(w + i) & (N - 1)], y2 = b[(w + i + 1) & (N - 1)], y3 = b[(w + i + 2) & (N - 1)];
    const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
  }
};
// A length on its way to another one, as a tape head that is moved. Whole samples when it has arrived: then nothing is lost.
struct Length {
  float now, step, to, at, goal; bool still;         // what is read, by how much it moves per sample, where that ends; without the drift; where it is going
  void Start() { now = to = at = goal; step = 0; still = true; }
  void Block(float drift, float one) {               // drift: samples beside the goal
    const float d = goal - at;
    now = to;
    at = fabsf(d) < .01f ? goal : at + Clip(.0012f * d, -5, 5);      // at most 5 in 12 samples: no faster than a fifth up
    to = std::max(1.0f, at + drift);                 // a small room that moves a lot
    still = to == now && at == goal && drift == 0; step = still ? 0 : (to - now) * one;
  }
};

bool Prime(int n) { for (int i = 2; i * i <= n; ++i) if (n % i == 0) return false; return n > 1; }
int NextPrime(float x) { int n = std::max(3, int(x)); while (!Prime(n)) ++n; return n; }

const int kStages = 6, kTaps = 48;
struct Side {
  Shelf low, high, tilt[2]; float edge[4];
  Line<131072> far; Length tap[kTaps]; float tap_base[kTaps], tap_gain[kTaps], echo[4];
  Line<32768> pre; Length wait;
  Line<16384> chain[kStages]; Length stage[kStages]; Drift stage_drift[kStages]; float stage_base[kStages];
  Line<2048> beside;
  Line<16384> line[8]; Length length[8]; Drift drift[8]; float base[8], gain[8], gain_bass[8], treble[8], bass[8];
};
}  // namespace

}  // namespace xxl
