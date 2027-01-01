// The effects board: Beads behind the send bus. Stereo in, stereo out, 48 kHz, blocks of 12.
#pragma once
#include <cstdint>
#include <vector>

#include "beads/dsp/processor.h"
#include "core/params.h"
#include "core/resampler.h"

namespace xxl {

class Effects {
 public:
  void Init();
  // In place. seed: -1 = only the button, 0 or 1 = the sequencer or the matrix plays it, beside the button.
  void Process(const float* p, int seed, float* l, float* r, int size);
 private:
  void Configure(int quality);
  beads::Processor processor_;
  std::vector<uint8_t> memory_[4];
  std::vector<uint16_t> reverb_;
  Resampler in_, out_;
  int quality_, fade_;
  bool seed_, locked_; int held_;      // the SEED button, as on Beads: a tap, or held for 1.5 seconds
};

}  // namespace xxl
