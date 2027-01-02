#include "core/crumple.h"

#include <cmath>

#include "core/voice.h"

namespace xxl {

// Gaps and lengths in milliseconds.
static const float kBlocks = kControlRate / 1000.0f;

float Crumple::Next(bool start, float velocity) {
  if (start) { age_ = 0; wait_ = 0; }
  value_ *= fall_;
  if (wait_ <= 0) {
    const float u = Draw(), height = start ? 1.0f : .15f + .85f * u * u;
    if (height > value_) { value_ = height; fall_ = expf(-1.0f / (kBlocks * (.8f + 6.0f * Draw() * Draw()))); }
    // The mean gap: from 4 ms (hard) or 14 ms (soft), twice that after 120 ms, at most 60 ms.
    const float mean = fminf((14.0f - 10.0f * velocity) * (1.0f + age_ / (120.0f * kBlocks)), 60.0f);
    const float close = Draw() < .45f ? .3f : 1.55f;                       // in groups
    wait_ = kBlocks * mean * close * -logf(1.0f - .99f * Draw());
  }
  wait_ -= 1; age_ += 1;
  return value_;
}

}  // namespace xxl
