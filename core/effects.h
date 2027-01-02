// The effects board: Beads (GRAINS) or a program of ODDCOAST or DUSTY SPRINGS or something WORN behind a send bus, one of them at a time. The engine has two of these. Stereo in, stereo out, 48 kHz, blocks of 12.
#pragma once
#include <cstdint>
#include <vector>

#include "beads/dsp/processor.h"
#include "core/rewind.h"
#include "core/lush.h"
#include "core/mist.h"
#include "core/silt.h"
#include "core/space.h"
#include "core/springs.h"
#include "core/worn.h"
#include "core/params.h"
#include "core/resampler.h"

namespace xxl {

class Effects {
 public:
  void Init(bool empty = false);
  // EMPTY, and nothing of the last type is left: what goes in comes out as it is, and Process need not be asked.
  bool Rests(const float* p) { return Pick(p) == &wire_ && now_ == &wire_ && !leaving_ && !fade_; }
  // In place. seed: -1 = only the button, 0 or 1 = the sequencer or the matrix plays it, beside the button.
  void Process(const float* p, int seed, float* l, float* r, int size);
  void Heard(float note) { springs_.Heard(note); worn_.Heard(note); }   // a note whose sound goes to the effect has started
  void Tempo(float bpm) { worn_.Tempo(bpm); }
 private:
  void Configure(int quality);
  void Grains(const float* p, int seed, float* l, float* r, int size);
  Effect* Pick(const float* p);        // null: GRAINS
  struct Wire : public Effect { void Reset() override {} void Process(const float*, int, float*, float*, int) override {} } wire_;
  Rewind rewind_;
  Spaces spaces_;
  Halls halls_;
  Mist mist_;
  Silt silt_;
  Springs springs_;
  Worn worn_;
  Effect* now_;
  int leaving_;                 // samples until the last type has faded out
  beads::Processor processor_;
  std::vector<uint8_t> memory_[4];
  std::vector<uint16_t> reverb_;
  Resampler in_, out_;
  int quality_, fade_;
  bool seed_, locked_; int held_;      // the SEED button, as on Beads: a tap, or held for 1.5 seconds
};

}  // namespace xxl
