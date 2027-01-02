// The sound models of Plaits once more, at 96 kHz: fewer harmonics fold back into false tones. Twice::Has says which models:
// those with noise, strings or drums get their character from 48 kHz and stay there.
// The same code is compiled a second time under another name (plaits2, see dsp.cmake), so this header names none of its types.
#pragma once

namespace xxl {

struct TwicePatch { float note, harmonics, timbre, morph, decay, colour, sub; int engine; bool trigger_patched; float trigger; };

class Twice {
 public:
  static bool Has(int engine) { return engine < 15 || engine == 16; }
  void Init();
  void Render(const TwicePatch& p, float* out, int n);      // n samples at 96 kHz, 24 at most. +/-1
 private:
  enum { kVoice = 24576, kRam = 65536 };
  alignas(16) char voice_[kVoice];
  alignas(16) char ram_[kRam];
  int engine_;
};

}  // namespace xxl
