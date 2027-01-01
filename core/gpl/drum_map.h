// The drum map of Grids, GPL3: with this folder in the build, the whole program is GPL3.
#pragma once
#include <cstdint>
namespace xxl {
class DrumMap {
 public:
  void Init() { shake_[0] = shake_[1] = shake_[2] = 0; }
  // Step 0..31. Bits 0-2: kick, snare and hat play. Bits 3-5: they are accented.
  int Evaluate(int step, uint8_t x, uint8_t y, uint8_t chaos, const uint8_t* fill, const uint8_t* random);
 private:
  uint8_t shake_[3];
};
}
