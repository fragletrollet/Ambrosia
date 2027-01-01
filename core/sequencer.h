// The sequencer of one part: one pattern of up to 64 steps, FILL between them, and the arpeggiator, which also takes the
// keys. Position comes from outside in quarter notes, so it follows a song that loops or jumps.
// A step is prepared first: all that is random about it is decided and its notes go to the chain (core/chain.h), up to half
// a step early if they are to come early. Then it is entered: its values count for the sources, the knobs and the buttons.
#pragma once
#include <cstdint>

#include "core/gpl/drum_map.h"
#include "core/params.h"
#include "core/pattern.h"

namespace xxl {

// What the sequencer plays on. Random values come from there too, so that DEJA VU brings all of a step back together.
struct Conductor {
  virtual ~Conductor() {}
  // Step `step` of the pattern is being prepared. From here to SeqPrepared the knobs are as this step has them.
  // round: how many times the pattern has gone round.
  // Returns what it can still fire, T_AMP and so on, or -1 if all it has are one-shots that have fired: then it is as if empty.
  virtual int SeqPrepare(int part, const PartPattern& pattern, int step, long round) = 0;
  virtual void SeqFired(int part, const PartPattern& pattern, int step) = 0;      // it plays: its one-shots are used
  virtual float SeqDraw(int part, int n) = 0;              // 0..1, for the step that is being prepared
  virtual bool SeqTime(int part, int when, int n) = 0;     // does it happen? n: number of the draw
  // early: how long until the note is due. length: in quarter notes, negative = until the next note. layers: T_AMP >> 1 and so on.
  virtual void SeqNote(int part, float pitch, float velocity, double size, double early, double length, int layers) = 0;
  virtual void SeqPrepared(int part) = 0;
  // The prepared step begins. fire: layers without a note. Sources have new values already.
  virtual void SeqEnter(int part, int step, int fire, double length) = 0;
  // The arpeggiator. keys: from the keyboard, otherwise from the step that plays.
  virtual void ArpNote(int part, bool keys, float pitch, float velocity, double size, double length, int layers) = 0;
  virtual float ArpDraw(int part) = 0;
};

struct StepOffsets { float transpose, length, velocity, chance; };      // what the matrix adds to every step
struct Keys { const int* down; const float* velocity; int count; float newest; bool arp; };      // on the keyboard. newest: the last one pressed, or -1. arp: they are for the arpeggiator

class Sequencer {
 public:
  Sequencer() { Init(0); }
  void Init(int part);
  // One control block. now, next: the pattern, and the one that takes over at `change` quarter notes.
  void Process(const float* p, const StepOffsets& add, const PartPattern& now, const PartPattern& next, double change, bool run, double beats, double step_beats, const Keys& keys, Conductor* out);

  int position() const { return position_; }               // 1..64, 0 = stopped
  const float* sources() const { return source_; }         // kNumSeqSources values, from SRC_STEP_CV1
  float* lfos() { return source_ + SRC_LFO1 - SRC_STEP_CV1; }
  void SetRandom(float v) { source_[SRC_SEQ_RANDOM - SRC_STEP_CV1] = random_ = v; }      // a played note has a new one
  void Sounds(bool on) { source_[SRC_STEP_GATE - SRC_STEP_CV1] = on; }
  double size() const { return size_; }                    // of a step

 private:
  struct Arp { bool on, keys; int note[16], count, at; float velocity; double next, end, size; int layers; };
  void Prepare(const float* p, const StepOffsets& add, const PartPattern& pattern, long n, double early, double span, const Keys& keys, Conductor* out);
  void Enter(const PartPattern& pattern, long n, double at, bool play, Conductor* out);
  void Arpeggio(const float* p, Arp* a, double beats, double span, Conductor* out);
  float Base(const float* p, const StepOffsets& add, const Keys& keys, Conductor* out);

  int part_, position_, walk_;
  bool running_;
  double expected_, size_;
  long entered_, prepared_;
  // of the step that is prepared
  int fire_; double length_; bool taken_, skipped_; float next_random_; Arp next_arp_;
  Arp step_arp_, key_arp_;
  float random_, random_before_, source_[kNumSeqSources];
  DrumMap drums_;
};

}  // namespace xxl
