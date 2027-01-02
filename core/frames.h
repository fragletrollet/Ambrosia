// FRAMES: the whole instrument on its way from one state to another, as between two keyframes. Each part has its sound here and its
// sound there, and FRAME, 0 to 1, says how far. Knobs glide. Where the insides of the two sounds (oscillators, mix, BODY, type of
// amplifier) cannot glide, a voice plays both and crosses over; filter, envelopes and EQ still glide, so a voice stays one voice.
// "Here" is what the parameters and patterns say. "There" comes along with the song: a whole setup, or other sounds for some parts.
#pragma once
#include <memory>
#include <string>

#include "core/radio.h"
#include "core/params.h"
#include "core/pattern.h"

namespace xxl {

// The other end. v: all parameters, pattern: one for each part.
struct There {
  bool whole = false;                                // a setup. Otherwise only sounds, for the parts in `parts`
  unsigned parts = 0;                                // bit 0 = part 1
  float v[kNumHost] = { 0 }; PartPattern pattern[kNumParts];
  std::string name[kNumParts + 1];                   // of the sounds, and of the setup
  bool empty() const { return !whole && !parts; }
  void ToAllStations(int set, int to = SET_ALL);                       // see preset_file.h
};
// As text: what a setup is, but only what differs from the normal values, with a few lines before. Nothing there: empty.
std::string WriteThere(const There& t);
bool ReadThere(const std::string& text, There* t);
std::string ThereIn(const std::string& setup);      // a setup in a file can have it behind its last line, where older versions do not look

// Is this one of the things that stay here: what is played with, and not what is played.
bool StaysHere(int p);
bool IsOfSteps(int p);                               // belongs to the patterns, which can stay too
// Has the other end its own value for this knob?
bool Travels(const There& t, int part, int p, bool steps);
// What a knob stands at on the way, for the panel. Switches turn in the middle.
float Between(int p, float here, float there, float x);
// A hand turns a knob by so much while the instrument is under way: both ends move, each as far as it is heard, and together by
// exactly this much. What one end has no room for is taken by the other one.
void TurnBetween(int p, float to, float x, float* here, float* there);

class Frames {
 public:
  Frames();
  void Begin(const There* there);                    // it must stay where it is. All parts are new
  void Changed(int part) { stale_ |= 1u << part; }   // its parameters here, or its steps
  void AllChanged() { stale_ = (1u << kNumParts) - 1; }
  // Works out what has changed. here: the parameters of each part, NUM_PARAMS apart. bank: the patterns here. Returns which parts. No allocation.
  unsigned Update(const float* here, const PartPattern* bank);

  // The sound of a part at x: q0 and q1, all parameters. Returns true if it needs both. At 0 and 1 they are exactly as saved.
  bool Sides(int part, float x, float* q0, float* q1) const;
  bool two(int part) const { return part_[part].two; }
  // What is not in the voices: the sequencer and its chain, the LFOs, the number of voices, the level, the tempo, the master EQ.
  float Of(int part, int p, float x) const;
  bool OfVoices(int p) const { return of_voices_[p]; }      // which of the two it is
  int Voices(int part, float x) const;
  // The pattern of a part at x, if this one plays here. Stamp changes when it does.
  void Pattern(int part, float x, const PartPattern& here, PartPattern* out) const;
  long Stamp(int part, float x, const PartPattern& here) const;
  // Tuning on the way. IN_KEY: the key goes round the circle of fifths, one note of the scale at a time, and every step, and every interval in a
  // sound, stays in the key of the moment. TAPE: both ends are bent towards each other like two tapes, so that they agree, while all of it slides
  // from one key to the other. AS_WRITTEN: the notes of both, as they are. At 0 and 1 all three are the same.
  enum { IN_KEY = TUNING_IN_KEY, TAPE = TUNING_TAPE, AS_WRITTEN = TUNING_AS_BEFORE }; int tuning = IN_KEY;      // FRAME_TUNING of this end
  int key(int side) const { return key_[side]; }      // the major scale its notes fit best, 0 = C
  int KeyAt(float x) const;
  int SideOf(int part, int step, float x, const PartPattern& here) const;      // where the step that plays comes from
  float InKey(float pitch, int side, float x) const;
  float Bent(int side, float x) const { return tuning != TAPE ? 0 : semis_ * (side ? x - 1 : x); }
  bool Pitched(int part, int side) const { return pitched_[side][part]; }
  // Effects: the knobs of each side, and if they are of one kind, so that one effect can glide.
  // slot: the first or the second effect.
  bool SameEffect(int slot) const { return same_effect_[slot]; }
  bool Together(int slot) const { return together_[slot]; }      // two kinds that the effects chip can play at once
  float Effect(int side, int p) const { return raw_[side][0][p]; }
  const char* why(int part) const { return part_[part].why; }      // what cannot glide, for the tests
  int dropped(int part) const { return part_[part].dropped; }      // lines of the matrix that found no place
 private:
  struct Part {
    float end[2][2][NUM_PARAMS];                     // side, and where: 0 = here, 1 = there
    bool two, turns, empty[2]; int slot_of[kNumSlots], dropped; char why[96];
  } part_[kNumParts];
  float raw_[2][kNumParts][NUM_PARAMS];
  bool locks_[2][kNumParts][NUM_PARAMS];             // knobs that steps have values for
  bool of_voices_[NUM_PARAMS], own_[NUM_PARAMS];
  const There* there_; unsigned stale_;
  bool same_effect_[2], together_[2], steps_;
  bool Walks(int part) const { return there_->whole && steps_ && !part_[part].empty[0]; }      // its steps go over, one by one
  bool Grid(int part, const PartPattern& here) const { return here.rate == there_->pattern[part].rate && !part_[part].empty[1]; }
  int key_[2] = { 0, 0 }, fifths_ = 0, semis_ = 0; bool pitched_[2][kNumParts] = {};
  void Keys(const PartPattern* bank);
  void Sound(int k); void Effects(const float* here);
};

}  // namespace xxl
