// REWIND, the first program of ODDCOAST: EQ > a long stereo reverb > two slightly detuned voices that play that reverb backwards, piece
// by piece, with the reverb itself underneath. Own code, after measurements of how such a chain of blocks sounds.
// 48 kHz, blocks of 12, no allocation: meant to run on the effects board as it is. The reverb belongs in the chip's own
// memory, the tape (8 MB) in the SDRAM.
#pragma once
#include <cstdint>

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

// What the knobs of EFFECTS mean here. At the knobs' defaults this is the sound that was chosen by ear.
namespace rewind {
float PieceSeconds(const float* p, int voice);       // how long one backwards piece of voice 0 or 1 sounds
float EdgeSeconds(const float* p, int voice);        // crossfade from one piece to the next
float LagSeconds(const float* p);                    // on top of the shortest possible
float DetuneCents(const float* p);                     // between the two voices
float DecaySeconds(const float* p);                  // until the reverb is 60 dB down
float Bright(const float* p);                        // -1 dark, 0 as the original, 1 no treble lost
void Balance(const float* p, float* back, float* forward);
}  // namespace rewind

class Rewind : public Effect {
 public:
  Rewind();
  ~Rewind() override;
  Rewind(const Rewind&) = delete;
  Rewind& operator=(const Rewind&) = delete;
  void Reset() override;                             // the tape is not cleared, only forgotten
  void Process(const float* p, int played, float* l, float* r, int size) override;
  struct State;
 private:
  State* s_;
};

}  // namespace xxl
