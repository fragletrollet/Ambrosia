// The second vactrol: the circuit of core/vactrol.h, lit by better cells.
// - A cell has traps, as cadmium sulphide has. While lit they fill, in the dark they let go slowly. So a cell falls fast and then
//   lingers, and after many hits, or a long one, it lingers brighter and longer: that is its memory.
// - Dim light turns it on more slowly than bright light. Data sheets: some 2.5 ms, and ten times as long to go dark.
// - The cell in front of its load also takes the level down, a little before the filter has closed: a low note does not hang at full level and then drop.
// - Flatter filters to and from the doubled rate: half a dB more at 15 kHz. They do not lower the false tones, which are the diodes at 192 kHz: 56 dB under the sound at worst.
#pragma once
#include "core/vactrol.h"
namespace xxl {
class Gate {
 public:
  void Init(float mismatch) { f_.Init(mismatch); n1_ = n2_ = t1_ = t2_ = hold_ = hit_ = 0; m_ = mismatch; Quiet(); }
  void Quiet() { f_.Quiet(); scale_ = 0; for (float& x : in_) x = 0; for (float& x : out_) x = 0; }
  void Hit(float light, float seconds) { hit_ = light; hold_ = seconds; }
  // As VactrolFilter::Light. traps 0..1: how many there are.
  void Light(float light, float decay, float curve, float traps, float dt) {
    if (hold_ > 0) { light = std::max(light, hit_); hold_ -= dt; }
    const float rise = 250 + 900 * sqrtf(light);
    Cell(&n1_, &t1_, light, decay, curve, traps, rise, dt);
    Cell(&n2_, &t2_, light, decay * (1 + m_), curve, traps, rise, dt);
    f_.Put(n1_, n2_);
  }
  float n() const { return n1_; }
  void Poles(float* g, float* k) const { f_.Poles(g, k); }
  // What is left of the level, 1 in full light. load: how lit it is where half is left.
  float Level(float load) const { return n1_ * (1 + load) / (n1_ + load); }
  void Set(const VactrolKnobs& k, float rate) { f_.Set(k, rate); }
  void Process(float* x, int n, float drive, float scale) {
    const float step = (2 * scale - scale_) / n;
    for (int i = 0; i < n; ++i) {
      in_[0] = in_[1]; in_[1] = in_[2]; in_[2] = in_[3]; in_[3] = drive * x[i];
      const float a = f_.Step(.5625f * (in_[1] + in_[2]) - .0625f * (in_[0] + in_[3])), b = f_.Step(in_[2]);
      // out_: 0..5 the last six, oldest first
      const float y = .5f * out_[3] + .28125f * (out_[2] + out_[4]) - .03125f * (out_[0] + a);
      out_[0] = out_[2]; out_[1] = out_[3]; out_[2] = out_[4]; out_[3] = out_[5]; out_[4] = a; out_[5] = b;
      scale_ += step; x[i] = scale_ * y;
    }
  }
 private:
  static void Cell(float* n, float* t, float light, float decay, float curve, float traps, float rise, float dt) {
    // In the dark the light falls as a power of time, not as an exponential: to a fortieth in some 60 ms, and to a hundredth of that in many times as long.
    const float root = sqrtf(*n), glow = traps * .06f * *t * sqrtf(*t);       // what the traps give back holds the cell up
    decay *= 1 + 3 * traps * *t;
    const float r = light > *n ? rise : (2 + 13.4f * curve * powf(*n, .7f)) / decay;
    *n += (std::max(light, glow) - *n) * (1 - expf(-r * dt));
    *t += (root - *t) * (1 - expf(-(root > *t ? 3.5f : (2 + 4.0f * *t) / decay) * dt));
  }
  VactrolFilter f_;
  float n1_, n2_, t1_, t2_, m_, hold_, hit_, scale_, in_[4], out_[6];
};
}  // namespace xxl
