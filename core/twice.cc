// Compiled with plaits renamed to plaits2 and OS = 2.
#include "core/twice.h"

#include <cstring>
#include <new>

#include "plaits/dsp/voice.h"

namespace xxl {

static inline plaits::Voice* At(char* p) { return reinterpret_cast<plaits::Voice*>(p); }

void Twice::Init() {
  static_assert(sizeof(plaits::Voice) <= kVoice, "kVoice is too small");
  memset(voice_, 0, sizeof(voice_));
  memset(ram_, 0, sizeof(ram_));
  new (voice_) plaits::Voice;
  stmlib::BufferAllocator allocator(ram_, sizeof(ram_));
  At(voice_)->Init(&allocator);
  engine_ = -1;
}

void Twice::Render(const TwicePatch& p, float* out, int n) {
  if (p.engine != engine_) { memset(ram_, 0, sizeof(ram_)); engine_ = p.engine; }      // as in Voice::Oscillator, and so is the list of waves
  if (p.engine == 13) {
    const int16_t** waves = reinterpret_cast<const int16_t**>(ram_);
    for (int i = 256; i < 272; ++i) waves[i] = plaits::wav_integrated_waves;
  }
  plaits::Patch patch;
  memset(&patch, 0, sizeof(patch));
  patch.note = p.note; patch.harmonics = p.harmonics; patch.timbre = p.timbre; patch.morph = p.morph;
  patch.engine = p.engine; patch.decay = p.decay; patch.lpg_colour = p.colour;
  plaits::Modulations m;
  memset(&m, 0, sizeof(m));
  m.trigger_patched = p.trigger_patched; m.trigger = p.trigger;
  plaits::Voice::Frame f[24];
  At(voice_)->Render(patch, m, f, n);
  for (int i = 0; i < n; ++i) out[i] = (f[i].out + p.sub * (f[i].aux - f[i].out)) * (1.0f / 32768.0f);
}

}  // namespace xxl
