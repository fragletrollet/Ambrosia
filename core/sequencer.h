// The sequencer of one part: sixteen steps with a branch each, random notes, or drums.
// Position comes from outside in quarter notes, so it follows a song that loops or jumps.
// Every step also has two control voltages and can press SEED or FREEZE of the effects, whatever plays the notes.
#pragma once
#include <cstdint>
#include <memory>

#include "core/gpl/drum_map.h"
#include "core/params.h"

namespace xxl {

struct NoteSink {
  virtual ~NoteSink() {}
  // offset: 0 = the sequencer's own part, 1 and 2 = the parts after it. Returns the part that got the note.
  // shift: how far a branch has moved the pitch, for a part that plays its own root.
  virtual int SeqOn(int part, int offset, int key, float pitch, float shift, float velocity) = 0;
  virtual void SeqOff(int part, int key) = 0;
  // The sources below have new values. What they modulate in the sequencer has to follow before the step plays.
  // step: 0..15 once the branch is decided too, -1 before.
  virtual void SeqStep(int part, int step, bool branch) {}
};

// What the matrix adds to every step.
struct StepOffsets { float transpose, length, velocity, chance; };
struct Keys { const int* down; int count; float newest; };      // on the keyboard. newest: the last one pressed, or -1

class RandomLines;    // the random generators with their state

class Sequencer {
 public:
  Sequencer();
  ~Sequencer();
  void Init(int part);
  // One control block.
  void Process(const float* p, const StepOffsets& add, bool run, double beats, double step_beats, const Keys& keys, NoteSink* sink);
  // A note from the keyboard goes through a branch as well. false: it does not sound. hits: how often it plays.
  bool Vary(const float* p, float chance, float* pitch, float* velocity, int* hits);

  int position() const { return position_; }     // 1..16, 0 = stopped
  float Also(const float* p, int n) const;       // more random values for the same step, -1..1. With DEJA VU they come back together
  const float* sources() const { return source_; }       // kNumSeqSources values, from SRC_STEP_CV1
  // The effects buttons. Steers: some step presses SEED, so the grains wait for it.
  bool steers_seed() const { return steers_seed_; }
  bool seed() const { return seed_left_ > 0; }
  bool freeze() const { return freeze_; }

 private:
  struct Line {
    int key, part; double left; bool tied, timed;
    int roll; double roll_left, roll_gap; float pitch, shift, velocity, gate; int offset;      // repeats that are still to come
  };
  struct Note { float pitch, velocity; double size; float gate; bool tie, timed; };      // size: length of the step in quarter notes
  void Play(int line, int offset, float pitch, float shift, float velocity, double beats, bool tie, bool timed, NoteSink* sink);
  void Hit(const float* p, int line, int offset, int branch, Note note, float root, NoteSink* sink);
  void Release(int line, NoteSink* sink);
  void Steps(const float* p, const StepOffsets& add, double beats, const Keys& keys, NoteSink* sink);
  void Drums(const float* p, const StepOffsets& add, double beats, const Keys& keys, NoteSink* sink);
  void Random(const float* p, const StepOffsets& add, double beats, double step_beats, const Keys& keys, NoteSink* sink);
  bool Enter(const float* p, const StepOffsets& add, long n, int step, double at, double size, NoteSink* sink);
  void Load(const float* p, int step);
  void Ramp(double phase, int step, int length);
  float Base(const float* p, const StepOffsets& add, const Keys& keys);
  float Chance(uint32_t* seed);
  float Draw(const float* p);
  void Loosen(const float* p, int step);         // how random the note of this step is

  int part_, mode_, position_, branch_, arp_;
  bool running_, jump_, rate_moved_, silent_;
  double expected_, size_, started_;
  long last_, last_hit_;
  Line line_[3];
  bool gate_[3];
  uint32_t seed_, seed2_;
  float history_[16]; int drawn_;      // for DEJA VU
  float random_, random_before_, uniform_;
  float random_note_, random_velocity_, random_gate_;
  float source_[kNumSeqSources];
  double seed_left_;
  bool freeze_, steers_seed_;
  DrumMap drums_;
  std::unique_ptr<RandomLines> lines_;
};

}  // namespace xxl
