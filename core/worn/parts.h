// Shared by RECORD, JUNK and BENT, the three groups of the fourth TYPE. No samples: every crackle is calculated. 48 kHz, stereo.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace xxl {
namespace worn {
const float kFs = 48000, kPi = 3.14159265f;
inline float Clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline float Mix(float a, float b, float t) { return a + (b - a) * t; }
inline float Geo(float a, float b, float t) { return a * powf(b / a, t); }
inline float Db(float d) { return powf(10, d / 20); }
struct Dice {
  uint32_t s;
  float Any() { s = s * 1664525u + 1013904223u; return float(int32_t(s)) * (1.0f / 2147483648.0f); }      // -1..1
  float One() { return .5f + .5f * Any(); }
  float Bell() { return (Any() + Any() + Any()) * 1.0f; }      // about a normal distribution, sigma 1
};
struct Svf {                                         // low, band and high pass in one
  float g, r, h, a, b;
  void Set(float hz, float q) { g = tanf(kPi * std::min(hz, 21000.0f) / kFs); r = 1 / q; h = 1 / (1 + r * g + g * g); }
  float low, band, high;
  void In(float x) { high = (x - r * a - g * a - b) * h; band = g * high + a; a = g * high + band; low = g * band + b; b = g * band + low; }
  float Low(float x) { In(x); return low; }
  float High(float x) { In(x); return high; }
  float Band(float x) { In(x); return band * r; }    // 1 at its middle
};
struct Pole { float z; float Low(float x, float k) { return z += k * (x - z); } };
inline float K(float hz) { return 1 - expf(-2 * kPi * hz / kFs); }
template <int N> struct Line {                       // N: a power of 2
  float x[N]; uint32_t w;
  void Write(float v) { x[w++ & (N - 1)] = v; }
  float Read(float d) const {                        // d >= 1
    const int i = int(d); const float f = d - i; const uint32_t n = w - 1 - i;
    const float a = x[(n + 1) & (N - 1)], b = x[n & (N - 1)], c = x[(n - 1) & (N - 1)], e = x[(n - 2) & (N - 1)];
    return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
  }
};
struct Pink { float a, b, c; float Get(float w) { a = .99765f * a + w * .099046f; b = .963f * b + w * .2965164f; c = .57f * c + w * 1.0526913f; return .2f * (a + b + c + w * .1848f); } };
// Something that wanders slowly between -1 and 1, without a period one could hear.
struct Wander { float from, to, t; float Get(Dice* d, float hz) { t += hz / kFs; if (t >= 1) { t -= 1; from = to; to = d->Any(); } const float u = t * t * (3 - 2 * t); return from + (to - from) * u; } };

// A small wooden box with a loudspeaker or a horn in it: a few modes, a narrow band, and a cone that rattles like paper when it is pushed.
struct Box {
  Svf mode[2][5], lo[2], hi[2]; float gain[5], much, rattle; Pole env[2];
  void Set(float amount, const float* hz, const float* db, float from, float to, float rattle_) {
    much = amount; rattle = rattle_;
    for (int c = 0; c < 2; ++c) { for (int i = 0; i < 5; ++i) mode[c][i].Set(hz[i] * (c ? 1.013f : 1), 5 + i), gain[i] = Db(db[i]) - 1; lo[c].Set(from, .8f); hi[c].Set(to, .9f); }
  }
  float Process(int c, float x, Dice* d) {
    if (much <= 0) return x;
    float y = x; for (int i = 0; i < 5; ++i) y += gain[i] * mode[c][i].Band(x);
    const float e = env[c].Low(fabsf(y), .002f), over = fabsf(y) - 1.9f * e;      // only the peaks reach the paper, at any loudness
    if (over > 0) y += rattle * over * d->Any();
    y = lo[c].High(hi[c].Low(y));
    return x + much * (y - x);
  }
};
inline float Safe(float y) { const float w = fabsf(y); return w > .8f ? y * (.8f + .19f * (1 - expf((.8f - w) / .19f))) / w : y; }
}
}
