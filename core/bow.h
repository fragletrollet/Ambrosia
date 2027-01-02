// A bowed string in a large, soft box, for BODY. A string as two delay lines that meet under the bow, where it sticks and slips;
// the noise of the hair only while it slips; a box of wide, low tones that overlap, with no throat in the middle.
// 48 kHz, no allocation. Own code.
#pragma once
#include <cstdint>

namespace xxl {

class Bow {
 public:
  void Init(uint32_t seed);      // every voice is another player with another instrument
  void Quiet();
  struct Knobs {
    float hz, ring;              // ring: 1 = as it is
    float press, hair, place, uneven;      // 0..1. Pressure, clean to rough, over the fingerboard to near the bridge, steady to unsteady
    float speed;                 // 0..1, how fast the bow goes: the envelope and the key
    bool down;                   // on the string
  };
  void Stroke();                 // a new one begins
  void Process(const Knobs& k, float* x, float mix, int n);      // in place. mix: 0 only what came in, 1 only the string and its box
 private:
  enum { kLine = 2048, kLow = 10, kHigh = 14, kTones = kLow + kHigh, kWalks = 6 };
  struct Walk { float from, to, at, step; };
  float Dice() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  float Roam(int i, float seconds);
  void Tune(const Knobs& k);
  void Seed(float speed);
  float Loudness(float hz) const;
  float nut_[kLine], bridge_[kLine];            // what left the bow on each side
  float cos_[kTones], sin_[kTones], re_[kTones], im_[kTones], out_[kTones];
  Walk walk_[kWalks];
  float hz_, ring_, place_, even_, even_hz_;
  float length_, short_, long_, keep_, soft_, lp_;      // in samples; what comes back of a wave, and how dull
  float grit_, grab_, bite_, slide_[2], hiss_[3], dust_, direct_[2], top_, dc_;
  float speed_, press_, fade_, mix_;
  int at_, late_, lift_, count_;
  bool held_, on_, stroke_;
  uint32_t seed_;
};

}  // namespace xxl
