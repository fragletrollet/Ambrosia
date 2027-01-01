// What the sequencer plays: sixteen patterns, each with up to 64 steps for every part. Kept outside the parameters,
// because a step has a dozen values and a music program should not have to list them all.
#pragma once
#include <memory>
#include <string>

#include "core/params.h"

namespace xxl {

const int kNumPatterns = 16, kMaxSteps = 64, kMaxPatternLocks = 256;
const float kTie = -1;                     // as a length: until the next note
enum { T_NOTE = 1, T_AMP = 2, T_FILTER = 4, T_MOD = 8, T_ALL = 15 };      // what a step fires
// A one-shot fires once, and then not again until it is armed: the same three bits again, kOnce places up. Which ones have
// fired is kept by the engine and not saved.
enum { kOnce = 3, T_TRIGS = T_AMP | T_FILTER | T_MOD, T_ONCE = T_TRIGS << kOnce, T_EVERYTHING = T_ALL | T_ONCE };

struct PatternStep {
  unsigned char bits = 0, when = W_ALWAYS;
  signed char note = 0, chord[3] = { 0, 0, 0 };      // from ROOT. chord: from note, 0 = none
  signed char micro = 0;                   // early or late, -50..50 % of a step
  float velocity = .8f, length = .5f;      // length: in steps, or kTie
  float cv[2] = { 0, 0 };
  bool empty() const { return !bits; }
};
// The step's own value for a knob, its own randomness, and when.
struct PatternLock {
  short step, to;                          // to: the parameter
  float value, random;                     // value: 0..1 of the range, or -1 = as the knob stands
  unsigned char when;
};
struct PartPattern {
  int length = 16, rate = 7;               // rate: see DivBeats
  PatternStep step[kMaxSteps];
  int num_locks = 0;
  PatternLock lock[kMaxPatternLocks];

  int Find(int step, int to) const { for (int i = 0; i < num_locks; ++i) if (lock[i].step == step && lock[i].to == to) return i; return -1; }
  bool HasLocks(int s) const { for (int i = 0; i < num_locks; ++i) if (lock[i].step == s) return true; return false; }
  bool Locks(int to) const { for (int i = 0; i < num_locks; ++i) if (lock[i].to == to) return true; return false; }
  bool Put(const PatternLock& l);          // adds it or replaces the one for the same step and knob. false: full
  void Drop(int i);
  bool empty() const;                      // as new
};

// One line of text. Reading accepts only what makes sense and returns false for anything else.
std::string WritePattern(const PartPattern& p);
bool ReadPattern(const std::string& text, PartPattern* p);

// All patterns of a song. Null: empty.
struct Bank {
  std::shared_ptr<const PartPattern> at[kNumPatterns][kNumParts];
  const PartPattern& Get(int pattern, int part) const;
};

// Songs from before 0.12 had their steps among the parameters, and three kinds of sequencer.
bool IsOld(const float* host);
void Convert(float* host, Bank* bank);     // to pattern 1. The old parameters go back to where they do nothing

}  // namespace xxl
