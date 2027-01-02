// DRY MIX for the vactrol filters: the input beside the output, before the VCA, so that both end with the note.
// The dry path runs through an all-pass with the cutoff and the damping of the filter: flat in level, turned in phase. With it the
// sum has the magnitude of a plain mix with the band-pass inverted, in which every MODE between low and high pass has its notch:
//   |m (D - 2 k s) + (1 - m) (lp + bp s + hp s^2)| = |m D + (1 - m) (lp - bp s + hp s^2)| for s = jw, D = s^2 + k s + 1.
// The band-pass alone cancels completely at the cutoff for m k = 1 - m. AnalogVoice does the same with its own states.
#pragma once
#include <algorithm>
namespace xxl {
class DryMix {
 public:
  void Off() { s1_ = s2_ = m_ = gate_ = gain_ = 0; old_[0] = old_[1] = 0; on_ = false; }
  bool on() const { return on_; }
  // in: what the filter got. x: what came out of it, both n samples at 96 kHz. mix 0..1. gain: of the dry, as the filter has in its pass band.
  // gate: how much further the dry is closed than the wet. g, k: of the filter. late: how many samples it takes, 0 or 2.
  void Process(const float* in, float* x, int n, float mix, float gain, float gate, float g, float k, int late) {
    if (!on_) { gain_ = gain; gate_ = gate; on_ = true; }
    const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, dm = (mix - m_) / n, dv = (gain - gain_) / n, dg = (gate - gate_) / n;
    for (int i = 0; i < n; ++i) {
      m_ += dm; gain_ += dv; gate_ += dg;
      const float now = late ? old_[0] : in[i]; old_[0] = old_[1]; old_[1] = in[i];
      const float v3 = now - s2_, v1 = a1 * s1_ + a2 * v3, v2 = s2_ + a2 * s1_ + a3 * v3;
      s1_ = 2 * v1 - s1_ + 1e-18f; s2_ = 2 * v2 - s2_;
      x[i] += m_ * (gate_ * gain_ * (now - 2 * k * v1) - x[i]);
    }
    m_ = mix; gain_ = gain; gate_ = gate;
    if (mix <= 0) Off();
  }
 private:
  float s1_ = 0, s2_ = 0, m_ = 0, gate_ = 0, gain_ = 0, old_[2] = { 0, 0 }; bool on_ = false;
};
}  // namespace xxl
