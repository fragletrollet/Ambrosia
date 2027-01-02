// DUSTY SPRINGS: a spring tank in stereo, and behind it ten strings that nobody plucks. They only ring along, on a flat bridge as that of a
// sitar, with dust on them and two pitch shifters in the way back. Four tanks: each is about twenty numbers and a seed.
// No recording is in here, and nothing taken sample by sample from one. 48 kHz, blocks of 12, no allocation after the start.
#pragma once
#include <cstdint>

#include "core/effect.h"
#include "core/params.h"

namespace xxl {

// What the knobs of EFFECTS mean here. At the knobs' defaults this is the sound that was chosen by ear.
namespace springs {
enum { TWELVE, GRAMPIAN, BRITISH, AKG, kNumTanks };                // the working names, after what each was measured against
extern const char* const kTankNames[kNumTanks];
float Haze(const float* p);                          // DENSITY: 0 only springs, 1 only strings
float Length(const float* p);                        // REVERB: how long the springs ring, 1 = as measured
float StringSeconds(const float* p);                 // SIZE
float Buzz(const float* p);                          // SHAPE
float Shimmer(const float* p);                       // FEEDBACK: how much goes round through the pitch shifters
int Interval(const float* p);                        // PITCH: semitones of the first shifter. In the middle 12
float PreDelay(const float* p);                      // TIME, seconds
float Dust(const float* p);                          // the four of the display page
float Tone(const float* p);                          // dB, treble up and bass down, or the other way
float Drive(const float* p);                         // how hard the springs are driven, 1 = as chosen
float DetuneCents(const float* p);                   // between the two shifters
}  // namespace springs

class Springs : public Effect {
 public:
  Springs();
  ~Springs() override;
  Springs(const Springs&) = delete;
  Springs& operator=(const Springs&) = delete;
  void Reset() override;                             // the strings keep their notes
  void Process(const float* p, int played, float* l, float* r, int size) override;
  void Heard(float note);                            // a note that goes to the effect has started: a string or two will be tuned to it
  struct State;
  float string_hz(int i) const;                      // for tests
  int used() const;                                  // floats of the memory for the coils, for tests
 private:
  State* s_;
};

}  // namespace xxl
