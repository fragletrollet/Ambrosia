// MIST, a program of ODDCOAST: a room without echoes. The sound is taken apart into 8192 narrow bands, a third of a second at a
// time. Every band remembers how loud it was and fades by itself, leaks slowly into its neighbours, and sounds on with a phase
// that wanders. So nothing repeats, nothing rings, and a note melts into a haze around its own pitch.
// Own code. 48 kHz, blocks of 12, no allocation while it runs. The work for each step is spread evenly over the blocks.
#pragma once
#include <cstdint>

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

namespace mist {
// At the knobs' defaults these are the sound that was chosen by ear. REVERB: seconds until a low note is 60 dB down.
float DecaySeconds(const float* p);
float Jump(const float* p);                          // DENSITY: how far the phases jump. 0 calm, 1 noise
float Spread(const float* p);                        // SIZE: how fast a band leaks into the next ones, 1 as chosen
float Swell(const float* p);                         // SHAPE to the right: seconds until a note has come up, beside the third of a second it always takes
float Clear(const float* p);                         // SHAPE to the left: 0 as chosen, 1 only the strongest bands
float PreDelay(const float* p);                      // TIME, seconds
float Bright(const float* p);                        // FEEDBACK: -1 dark, 0 as chosen, 1 the treble lives as long as the rest
float Tone(const float* p);                          // decibels
float Width(const float* p);                         // 0 mono, 1 as chosen, 2
}

class Mist : public Effect {
 public:
  Mist();
  ~Mist() override;
  Mist(const Mist&) = delete;
  Mist& operator=(const Mist&) = delete;
  void Reset() override;
  void Process(const float* p, int played, float* l, float* r, int size) override;
  struct State;
 private:
  State* s_;
};

}  // namespace xxl
