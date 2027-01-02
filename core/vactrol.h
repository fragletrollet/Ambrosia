// A vactrol filter as a circuit: two light-dependent resistors in a Sallen-Key low pass (the plan of the Buchla 292, as
// published by Parker and D'Angelo, DAFx 2013), with resonance fed back through an amplifier whose diodes limit it, as
// in the Korg MS-20. That pairing is what the Borg filters are described as. Not their schematic, which I have not seen.
#pragma once
#include <algorithm>
#include <cmath>
namespace xxl {
struct VactrolKnobs { float top, reso, mode, leak; };   // top: Hz when fully lit, reso: 1 = where it starts to sing, mode: 0 low pass, .5 band pass, 1 high pass, leak: ohms
class Gate;
class VactrolFilter {
 public:
  // mismatch: the second cell is this much slower and less bright than the first
  void Init(float mismatch) { n1_ = n2_ = su_ = sv_ = v_ = memory_ = last_ = hold_ = hit_ = 0; m_ = mismatch; }
  void Quiet() { su_ = sv_ = v_ = last_ = 0; }
  void Hit(float light, float seconds) { hit_ = light; hold_ = seconds; }
  // Light in the two cells, once every dt seconds. light 0..1. decay 1 = as tuned. curve: how much faster a bright cell fades than a dim one, 20 = as tuned.
  void Light(float light, float decay, float curve, float remember, float dt) {
    if (hold_ > 0) { light = std::max(light, hit_); hold_ -= dt; }
    memory_ += (n1_ - memory_) * dt * (n1_ > memory_ ? 4.0f : .8f);      // what has been lit for a while, or often, closes more slowly
    decay *= 1 + 3 * remember * memory_;
    Cell(&n1_, light, decay, curve, dt);
    Cell(&n2_, light, decay * (1 + m_), curve, dt);
  }
  void Put(float a, float b) { n1_ = a; n2_ = b; }      // the light worked out elsewhere
  float n() const { return n1_; }
  // The same two poles as a state-variable filter at half this rate: g, and the damping for small signals. From R1, R2 and the capacitors, leak left out.
  void Poles(float* g, float* k) const {
    const float w = std::min(sqrtf(a1_ * g_), .6f);
    *g = 2 * w / (1 - w * w); *k = std::min(std::max(w * ((1.22f / 4.92f - k_ * b_) / a1_ + 1 / g_), .02f), 4.0f);
  }
  void Set(const VactrolKnobs& k, float rate) {
    const float C1 = 1e-9f, C2 = 220e-12f, C3 = 4.7e-9f, Ct = C2 + C3, h = .5f / rate;
    // Lit resistance from the top frequency; in the dark some 20 megohms.
    const float r0 = 1.0f / (6.2832f * k.top * sqrtf(C1 * Ct));
    const float R1 = std::min(r0 / std::max(n1_, 1e-6f), 2e7f), R2 = std::min(r0 * (1 + .3f * m_) / std::max(n2_, 1e-6f), 2e7f);
    a1_ = h / (R1 * Ct); a2_ = h / (R2 * Ct); g_ = h / (R2 * C1); k_ = C3 / Ct;
    b_ = k.reso * (2 * C1 + C2 + C3) / C3 - 1;      // at reso 1 it sings, with equal cells
    const float q = 1 + a1_ + a2_;
    iq_ = 1 / q; p_ = q * (1 + g_ + h / (k.leak * C1)) - g_ * a2_; q_ = q; gk_ = g_ * k_;
    // The input goes to the resistor for low pass, to the foot of the big capacitor for band pass, to the foot of the small one for high pass.
    low_ = a1_ * std::max(1 - 2 * k.mode, 0.0f); band_ = k_ * (1 - fabsf(2 * k.mode - 1)); high_ = std::max(2 * k.mode - 1, 0.0f);
  }
  // Volts in, volts out, 24 samples at 96 kHz, worked out at twice that. The diodes open at .6 V.
  void Process(float* x, int n, float drive, float scale) {
    for (int i = 0; i < n; ++i) { const float in = drive * x[i]; const float a = Step(.5f * (last_ + in)); last_ = in; x[i] = scale * (a + Step(in)); }
  }
 private:
  friend class Gate;
  static void Cell(float* n, float light, float decay, float curve, float dt) {
    const float r = light > *n ? 900.0f : 7.0f * (1 + curve * sqrtf(*n)) / decay;
    *n += (light - *n) * (1 - expf(-r * dt));
  }
  // Trapezoidal, and Newton for the diodes: the resonance amplifier has gain 1 + b_ for small signals, and when the diodes open only
  // the plain follower is left, F(v) = v + b_ v / sqrt(1 + (v b_ / .6)^2). Two rounds, written with few divisions.
  inline float Step(float in) {
    const float u0 = su_ + (band_ + low_) * in, R = q_ * (sv_ + high_ * in) + g_ * u0;
    float v = v_, F;
    if (b_ > 0) {
      const float z = b_ * (1 / .6f), A = p_ - gk_, G = gk_ * b_;
      float s2 = 1 + z * z * v * v, s = sqrtf(s2);
      v -= s2 * ((A * v - R) * s - G * v) / (A * s2 * s - G);
      s2 = 1 + z * z * v * v; const float w = 1 / sqrtf(s2), x = G * w, step = (A * v - R - x * v) / (A - x * w * w);
      F = v + b_ * v * w - (1 + b_ * w * w * w) * step; v -= step;
    } else {
      v = R / (p_ - gk_ * (1 + b_)); F = (1 + b_) * v;
    }
    const float u = (u0 + a2_ * v + k_ * F) * iq_ - k_ * F - band_ * in;
    sv_ = 2 * (v - high_ * in) - sv_; su_ = 2 * u - su_; v_ = v;
    return v;
  }
  float hit_ = 0, hold_ = 0, memory_ = 0, last_ = 0, n1_ = 0, n2_ = 0, m_ = 0, su_ = 0, sv_ = 0, v_ = 0;
  float a1_, a2_, g_, k_, b_, iq_, p_, q_, gk_, low_, band_, high_;
};
}  // namespace xxl
