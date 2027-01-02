// TYPE, AMOUNT and MOVE on the page FILTER: a digital filter of every voice, between BODY and the EQ of the voice, and so in front of DRIVE and the
// analog filter, which stay as they are. 48 kHz, no allocation. Own code.
// CLIMB: a phaser whose notches rise for ever. Fourteen all-passes spread over the octaves, and a loop round them that moves everything by a fraction of a Hz.
// MOUTH: the resonances of a throat, from u over o, a and e to i. The vowels are the averages of men in Peterson and Barney (1952).
// UNI-VIBE: eight all-passes in four unequal pairs, each bending a little, a lamp that moves them, and a loop round them. After the unequal stages, the uneven
// lamp and the soft clipping of the Uni-Vibe in DAFx 2019 paper 31. That one has four stages and no loop.
#pragma once
#include "core/params.h"
#include "core/spectral_filter.h"

namespace xxl {

// How often a notch takes the place of the one above it, in Hz. The middle of MOVE stands still, left falls.
float ClimbHz(float move);
float VibeHz(float move);               // the lamp, .05 to 6 Hz
// SPECTRAL LP: AMOUNT is the depth of the spectral AM, MOVE the cutoff. See core/spectral_filter.h.

class VoiceFilter {
 public:
  void Init(int index);                 // every voice has another throat
  void Start();                         // the first block of a note: nothing of the last one is left
  struct Note { bool strike; float velocity, hz; };      // what SPECTRAL LP knows of it
  void Process(float* x, int type, float amount, float move, float phase, const Note& note, int n);      // in place. phase: where CLIMB is in this part, 0..1, for a note that starts. For UNI-VIBE where the lamp is now
  bool idle() const { return !type_; }
 private:
  enum { kStages = 14, kBands = 4 };
  void Climb(const float* in, float* out, float feedback, float hz, int n);
  void Mouth(const float* in, float* out, float more, float move, int n);
  void Vibe(const float* in, float* out, float feedback, float phase, int n);
  int type_;
  float fade_, amount_, move_, size_, loud_;      // loud_: what makes it as loud as what came in
  bool first_;
  SpectralFilter spectral_;
  float in_power_, out_power_;
  float all_[kStages], back_, slow_, phase_, late_;
  float ax_[4][2], ay_[4][2], bx_[4][2], by_[4][2];      // two chains, a quarter turn apart
  float g_[kBands], a_[kBands], k_[kBands], w_[kBands], low_[kBands], band_[kBands], chest_;
  float c_[4]; bool lit_;
};

}  // namespace xxl
