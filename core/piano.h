// PIANO: recordings of two soft, close pianos, with a reader for every note, so that chords have their own pitches. RADIO plays one
// recording for everybody; this is the other way. The same rules: from memory only, no allocation, whoever owns the engine brings
// the recordings. 48 kHz, blocks of 12.
#pragma once
#include <cstdint>

#include "core/modulation.h"

namespace xxl {

enum { PIANO_GRAND = 3, PIANO_UPRIGHT, PIANO_TAPE, PIANO_DRUMS };      // after OFF and the two radios. PIANO_TAPE: the grand printed on an old tape and then slowed down. It is a little late, sags, and never finds its pitch quite. PIANO_DRUMS: twelve drums, one on each key of an octave. From C4 as recorded, an octave lower half as fast

struct PianoSet {
  struct Note { const int16_t* data; int length; float key; const int16_t* small[2]; };      // key: what it is tuned to
  struct One { enum { kMax = 32 }; Note at[kMax]; int count; } piano[2];      // grand, upright. From low to high
  enum { kDrums = 12 }; struct Drum { Note at[3][2] = {}; int layers = 0; } drum[kDrums];      // how hard, and two takes of each
  Note wood[8];                                                             // four dampers, four times the pedal
};
// Unpacks them at the first call, 29 MB: never on the audio thread.
const PianoSet& BuiltInPianos();

// How the speed of the tape wanders. One machine for all notes, in the engine. Semitones at full age.
class Tape {
 public:
  void Init(uint32_t seed);
  void Process();                        // once per block
  float bend() const { return bend_; }
  float dip() const { return dip_; }     // 0..1: dust under the head, the sound goes away for a moment
 private:
  float Noise() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  uint32_t seed_; float from_, to_, at_, reel_, flutter_[2], shake_, bend_, dip_, dip_to_;
};

struct PianoKnobs {
  int kind;                              // PIANO_GRAND and so on
  float key;                             // the key alone, for the drums
  float note, pitch;                     // the key that was pressed, and where the pitch is now. MIDI notes
  float age, tone, wood;                 // 0..1: tape, how bright, and the noise of the keys and the pedal. Drums: how long they ring, 1 = as recorded
  float velocity;
  bool strike, gate;
};

class Piano {
 public:
  void Init(uint32_t seed);
  void Reset();                          // nothing of an older note
  void Process(const PianoSet* set, const Tape* tape, const PianoKnobs& k, float* out);
 private:
  struct Head { const PianoSet::Note* note; double at; };
  float Noise() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }
  static float Read(Head* h, double step);
  Head now_, old_; int fade_; double step_, old_step_;
  struct Knock { const PianoSet::Note* note; int at; float level; } knock_[2];
  const PianoSet* set_;
  bool gate_; int count_, late_, key_; float sag_, age_of_note_, ring_, old_ring_;
  float low_, loss_, bump_[2], tone_, hiss_, rumble_, age_;
  uint32_t seed_;
};

}  // namespace xxl
