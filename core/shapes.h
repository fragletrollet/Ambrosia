// The fourth type of envelope: eight drawn curves that no attack and decay can make. They are drawings of my own, and only the
// idea of an envelope that plays a stored curve is that of other modules. Corner points and not samples, so that a hit has the
// same edge in 5 ms and in 16 s.
#pragma once
#include <cstdint>

namespace xxl {

enum { SHAPE_BOUNCE, SHAPE_STUMBLE, SHAPE_STUTTER, SHAPE_SLAP, SHAPE_WOBBLE, SHAPE_SIGH, SHAPE_STAIRS, SHAPE_CREAK, kNumShapes };
extern const char* const kShapeNames[kNumShapes];
// Each has a stretch of the slider for itself, and between two they mix. 0 to 1: how much of the next one is in it.
float ShapeAt(float slider, int* shape);

class ShapeEnvelope {
 public:
  void Init(uint32_t seed) { seed_ = seed * 0x9e3779b9u + 1; Restart(); }
  void Restart() { value_ = 0; at_ = 1; running_ = false; warp_ = bend_ = hurry_ = 0; corner_[0] = corner_[1] = 0; }
  // Once per block. p = first ENVx_TIME parameter: slider 1 TIME, 2 SHAPE, 3 WARP, 4 BEND, 5 VARY, 6 HOLD.
  float Process(const float* p, bool rising, bool gate, float speed);
  bool running() const { return running_; }      // there is more to come, also when it is silent now
 private:
  float Random();      // -1 to 1
  uint32_t seed_;
  float value_, at_, warp_, bend_, hurry_;
  short corner_[2];
  bool running_;
};

enum { HOLD_KEY, HOLD_ONCE, HOLD_LOOP };
inline int ShapeHold(float slider) { return slider < .33f ? HOLD_KEY : slider < .67f ? HOLD_ONCE : HOLD_LOOP; }
float ShapeSeconds(float slider);         // TIME: 0.1 to 25.6 s. Shorter than that, nobody hears a shape
float ShapeKeyUp(const float* p);         // where in the curve, 0 to 1, it waits for the key to be let go

}  // namespace xxl
