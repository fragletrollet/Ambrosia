// What every effect behind the TYPE button looks like to the rest. All of them read the same knobs (FX_DENSITY and on) and
// give them their own meaning. Another program of ODDCOAST is: a class like this, a name in kPrograms (core/params.cc), a
// line in Effects::Pick.
#pragma once

namespace xxl {

class Effect {
 public:
  virtual ~Effect() {}
  virtual void Reset() = 0;                          // silence, and cheap enough for the audio thread
  // In place, at most 12 samples. played: 1 while the sequencer or the matrix presses SEED.
  virtual void Process(const float* p, int played, float* l, float* r, int size) = 0;
};

}  // namespace xxl
