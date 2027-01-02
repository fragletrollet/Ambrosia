// Three large spaces, programs of ODDCOAST beside REWIND: VOID, FOSSIL and GONG (working names). One structure: EQ > soft
// echoes that swell (not in VOID) > pre-delay > a chain of allpass loops > eight delay lines on each side that feed each other.
// Own code, after measurements of how such spaces sound. 48 kHz, blocks of 12, no allocation: meant for the effects board,
// with its 4 MB in the SDRAM. The three share one memory, since only one runs at a time.
#pragma once
#include <memory>

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

// What the knobs of EFFECTS mean here. At the knobs' defaults these are the sounds that were chosen by ear.
namespace space {
enum { VOID, FOSSIL, GONG, kNumSpaces };
float DecaySeconds(const float* p, int which);       // until it is 60 dB down, after the swell
float Scale(const float* p);                         // of every distance in the room
float Near(const float* p);                          // 1 = first echoes in front, 0 as chosen, -1 only the tail
float PreDelay(const float* p);                      // on top of the room's own, seconds
float Echoes(const float* p);                        // 1 as chosen, less: single echoes
float Bright(const float* p);                        // -1 dark, 0 as chosen, 1 no treble lost
float Tone(const float* p);                          // decibels, + = brighter
float Width(const float* p);                         // 0 mono, 1 as chosen, 2
float Movement(const float* p, int which);           // milliseconds
}  // namespace space

class Spaces {
 public:
  Spaces();
  ~Spaces();
  Spaces(const Spaces&) = delete;
  Spaces& operator=(const Spaces&) = delete;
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
  Program program_[space::kNumSpaces];
};

}  // namespace xxl
