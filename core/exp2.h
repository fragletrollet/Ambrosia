// 2 to the power of x, in single precision throughout. The library function of the Pico 2 works it out in double precision,
// which takes many times longer. Relative error below 2.5e-7, two or three steps of the last binary place.
#pragma once
#include <cstdint>
#include <cstring>

namespace xxl {
inline float Exp2(float x) {
  x = x < -126.0f ? -126.0f : x > 127.0f ? 127.0f : x;
  const int whole = int(x + 127.5f) - 127;          // the nearest whole number
  const float t = x - float(whole);                 // -0.5..0.5
  const float y = 1.0f + t * (.693147181f + t * (.240226507f + t * (.0555041087f + t * (.00961812911f + t * (.00133335581f + t * .000154035304f)))));
  const uint32_t bits = uint32_t(whole + 127) << 23;
  float scale;
  memcpy(&scale, &bits, 4);
  return y * scale;
}
inline float Exp10(float x) { return Exp2(x * 3.32192809f); }
}  // namespace xxl
