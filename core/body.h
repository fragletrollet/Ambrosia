// BODY: a thing of wood, clay, metal, wire or music box teeth that every voice can strike, or shake with its oscillators. A bank of modes whose spacing and decay
// follow the material, a strike with a force and a place, and a small box around it that does not follow the note.
// 48 kHz, no allocation. Own code; the numbers come from measurements of wooden drums, a clay pot and plates, not from any module.
#pragma once
#include <cstdint>

#include "core/params.h"

namespace xxl {

class Body {
 public:
  void Init(uint32_t seed);                          // every voice is another piece of the same make
  void Quiet();                                      // nothing rings any more
  // material: BODY_WOOD and on. ring: length of everything, 1 = as measured. uneven: 0..1
  void Set(int material, float hz, float ring, float uneven, float place = .25f);
  // force 0..1, hard 0..1 (felt to steel), place 0..1 along the thing
  void Strike(float force, float hard, float place);
  void Process(float* x, float mix, int n);          // in place. mix: 0 only what came in, 1 only the body
 private:
  enum { kModes = 60, kBox = 4 };
  float Dice() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  void Build();
  void Box();
  void Place();
  void Tune();
  float Loss(float hz) const;
  float Small() const;
  float Loudness(float seconds, float crack) const;
  float cos_[kModes], sin_[kModes], re_[kModes], im_[kModes], out_[kModes];      // decaying, turning arrows
  float ratio_[kModes], level_[kModes], shape_[kModes], odd_[kModes], phase_[kModes];
  float box_cos_[kBox], box_sin_[kBox], box_re_[kBox], box_im_[kBox];
  float hz_, ring_, uneven_, force_, place_, bend_, crack_, fade_, low_, loud_, mix_, gain_, heard_[2], came_, leant_;
  int n_, material_, left_, length_, count_;
  bool moved_;
  uint32_t seed_;
};

}  // namespace xxl
