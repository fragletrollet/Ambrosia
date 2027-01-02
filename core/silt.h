// SILT, a program of ODDCOAST: repeats in a slow rhythm, from side to side. Every round they sink a little: darker, more blurred
// and a little more out of tune, as on a tired tape, until only a pad is left.
// Own code. 48 kHz, blocks of 12, no allocation while it runs: meant for the effects board, with its 1 MB in the SDRAM.
#pragma once

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

// At the knobs' defaults this is the sound that was chosen by ear.
namespace silt {
float Beat(const float* p);                          // SIZE: seconds from one repeat to the next, the blur's own 0.16 s included
float DecaySeconds(const float* p);                  // until it is 60 dB down at 400 Hz: REVERB, less what the filters take every round
float Blur(const float* p);                          // DENSITY: 1 as chosen, 0 clean repeats
float Cloud(const float* p);                         // SHAPE: 0 only the repeats, .5 as chosen, 1 only the haze around them
float PreDelay(const float* p);                      // TIME: seconds before the first repeat, on top of the beat
float Bright(const float* p);                        // FEEDBACK: -1 dark, 0 as chosen, 1 the repeats stay as they are
float Tone(const float* p);                          // decibels
float Width(const float* p);                         // 0 mono, 1 as chosen, 2
float Sway(const float* p);                          // 1 as chosen, 0 stands still
}  // namespace silt

class Silt : public Effect {
 public:
  Silt();
  ~Silt() override;
  Silt(const Silt&) = delete;
  Silt& operator=(const Silt&) = delete;
  void Reset() override;
  void Process(const float* p, int played, float* l, float* r, int size) override;
  struct State;
 private:
  State* s_;
};

}  // namespace xxl
