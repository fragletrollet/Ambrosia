// CRUMPLE: a source of short, irregular bursts, like paper or foil that gives way crease by crease. Calculated, not measured.
// It starts with the note, always with one full crease, so a hit has its attack. After that they come at random: thick at first and
// thinner with time, in little groups, mostly small ones and now and then a big one. A hard hit creases faster than a soft one.
// Off the beat of everything else on purpose: with the same note no two are the same.
#pragma once
#include <cstdint>

namespace xxl {

class Crumple {
 public:
  void Init(int seed) { random_ = 0x9e3779b9u * uint32_t(seed + 1); value_ = 0; fall_ = .5f; wait_ = 1e9f; age_ = 0; }
  float Next(bool start, float velocity);           // once per block, 0 to 1
 private:
  float Draw() { random_ = random_ * 1664525u + 1013904223u; return float(random_ >> 8) * (1.0f / 16777216.0f); }      // its own, so that the other dice fall as before
  uint32_t random_;
  float value_, fall_, wait_, age_;                 // times in blocks
};

}  // namespace xxl
