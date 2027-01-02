// Four halls, programs of ODDCOAST: VELVET (lush and always moving), DAWN (the tail climbs by octaves), UNDERTOW (it goes down by
// octaves) and WILT (it slowly sinks in pitch). Built like the rooms of core/space.h, and with two things more: every line drifts
// between the sides by itself, and what comes out goes through a pitch shifter, loses its treble and goes in again on the other
// side. A file of its own, because the first three rooms must stay as they are to the last bit.
// Own code. 48 kHz, blocks of 12, no allocation: meant for the effects board, with its 4 MB in the SDRAM.
#pragma once

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

// SIZE, SHAPE, TIME, DENSITY, FEEDBACK, tone and width mean what they do in space.h. These depend on the hall.
namespace lush {
enum { VELVET, DAWN, UNDERTOW, WILT, kNumHalls };
float DecaySeconds(const float* p, int which);       // about: until all of it is 60 dB down
float Movement(const float* p, int which);           // milliseconds
bool Shifts(int which);
float Shift(const float* p, int which);              // semitones each time round
}  // namespace lush

class Halls {
 public:
  Halls();
  ~Halls();
  Halls(const Halls&) = delete;
  Halls& operator=(const Halls&) = delete;
  Effect* at(int which) { return &program_[which]; }
  struct State;
 private:
  class Program : public Effect {
   public:
    void Reset() override;
    void Process(const float* p, int played, float* l, float* r, int size) override;
    State* s; int which;
  };
  State* s_;
  Program program_[lush::kNumHalls];
};

}  // namespace xxl
