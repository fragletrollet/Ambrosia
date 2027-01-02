// SHOAL: a source of up to 512 sine waves, as a school of fish. They leave the harmonics of the note, each in its own time, and
// gather round the notes of a chord, over a few seconds. And a basin of water lies over them: every note throws a stone in it, its
// crests let sines through and its troughs hide them. Own code. 48 kHz, blocks of 12, no memory allocation, no tables to fill.
// There is no aliasing: a sine that would come near 20 kHz is silent.
#pragma once
#include <cstdint>

#include "core/modulation.h"

// Groups of four sines. 128 reach 20 kHz from the note G#0 (26 Hz: 13 kHz) on; fewer save a small processor work on low notes.
// Parts: how many blocks it takes until every sine has looked at the knobs. Between two looks loudness and pitch go in straight lines.
#ifndef XXL_SHOAL_GROUPS
#define XXL_SHOAL_GROUPS 128
#endif
#ifndef XXL_SHOAL_PARTS
#define XXL_SHOAL_PARTS 2
#endif

namespace xxl {

enum { kShoal = 7 };              // as a value of OSC_A_RADIO, after the pianos and the drums. The last one there is room for
const int kNumShoalChords = 5;
extern const char* const kShoalChords[kNumShoalChords];
inline int ShoalChord(float v) { const int i = int(v * kNumShoalChords); return i < 0 ? 0 : i >= kNumShoalChords ? kNumShoalChords - 1 : i; }
float ShoalHz(float cut, float note);      // where the steep low pass is. cut: 0..1

struct ShoalKnobs {
  float note;                     // MIDI, where the pitch is now
  float chord, cut, gather;       // 0..1: HARMONICS, TIMBRE, MORPH
  float water, flow;              // 0..1: how much of it, and how fast
  float velocity;
  bool strike;
};

class Shoal {
 public:
  void Init(uint32_t seed);
  void Reset() { clear_ = true; }      // nothing of an older note
  void Process(const ShoalKnobs& k, float* out);
  float gathered() const { return gathered_; }
 private:
  enum { kGroups = XXL_SHOAL_GROUPS, kParts = XXL_SHOAL_PARTS, kModes = 20, kGrid = 65 };
  typedef float V __attribute__((vector_size(16)));
  typedef int32_t I __attribute__((vector_size(16)));
  static V Exp2(V x);
  float Noise() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  void Water(const ShoalKnobs& k);
  void Chord(int chord);
  void Look(int g, const ShoalKnobs& k, float centre, float cut);
  struct Group { V s, c, e, turn, amp, step, e_to, to, at, home, perch, when, sway, sway_to, glow, glow_to; } group_[kGroups];
  float height_[kGrid], place_[kModes], speed_[kModes];
  float gathered_, level_, sum_[kParts];
  int chord_, tick_; uint32_t seed_; bool clear_, live_[kGroups];
};

}  // namespace xxl
