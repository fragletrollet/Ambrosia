// The whole instrument: 16 voices shared by 8 parts, sequencers, buses, effects and output equaliser. 48 kHz inside.
#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "core/chain.h"
#include "core/effects.h"
#include "core/zeroed.h"
#include "core/modulation.h"
#include "core/pattern.h"
#include "core/sequencer.h"
#include "core/voice.h"
#include "model/analog.h"

namespace xxl {

class Engine : private Conductor {
 public:
  Engine();
  void Init();
  void Set(int host_index, float value);           // any parameter of any part
  float Get(int host_index) const;
  float* params(int part) { part_[part].planned = false; return part_[part].params; }      // ask again for every change
  // The steps, for the sequencer. They may be changed between two blocks of sound. Which pattern plays: PATTERN of part 1.
  PartPattern& pattern(int pattern, int part) { return bank_[pattern * kNumParts + part]; }
  // Another pattern in place of an old one. One-shots that are new are armed, and the others stay as they are.
  void SetPattern(int pattern, int part, const PartPattern& p);
  void Arm(int pattern, int part, int first, int count);      // the one-shots of these steps
  void ArmAll() { std::fill(used_.begin(), used_.end(), (unsigned char)0); }
  int used(int pattern, int part, int step) const { return used_[(pattern * kNumParts + part) * kMaxSteps + step]; }      // T_AMP and so on: one-shots that have fired
  int playing_pattern() const { return now_; }
  void Midi(const uint8_t* data, int size);
  // The song position of the music program. valid = false: there is none, the sequencer uses its own clock.
  void SetHost(bool valid, float bpm, double beats, bool playing);
  void Render(float* left, float* right);          // kBlock samples
  // The two halves of Render that the controller of the instrument needs: it makes no sound. Every 250 microseconds
  // Control, then MoveEffects, which leaves the effects and the master EQ as they are to be in params(0) until Done.
  void Control();
  int MoveEffects();                               // returns who plays SEED: -1 = nobody, otherwise 0 or 1
  void Done();
  void AllNotesOff();

  int SoundingMask() const;                        // bit n = voice n+1, for the panel's lights
  int position(int part) const { return part_[part].sequencer.position(); }
  int buttons() const { return buttons_; }         // what the sequencers press: bit 0 SEED, bit 1 FREEZE
  // The latest keys, for recording: see KeyEvent.
  enum { kKeyEvents = 8 };
  int key_event(int i) const { return key_event_[i]; }

  void (*watch)(int part, int id, float pitch, float velocity, int layers) = nullptr;      // for tests: a note starts, ends (layers -1) or fires without a note (id -1)

 private:
  // The knobs for which a step has its own value, worked out when the step comes.
  enum { kMaxLocks = 16, kEarly = 16 };
  struct Locks { int count; int layers; struct { short param; float value; } at[kMaxLocks]; };
  struct Key { int id; float pitch; };
  struct Out : ChainSink {                         // the end of the chain of a part: its voices
    Engine* engine; int part;
    void ChainOn(int id, float pitch, float velocity, float random, int tag, bool slide) override;
    void ChainOff(int id) override { if (engine->watch) engine->watch(part, id, 0, 0, -1); engine->NoteOff(part, id); }
  };
  struct Part {
    float params[NUM_PARAMS];                      // shared parameters are used from part 1 only
    Shared shared; bool planned;                   // false: shared.matrix is out of date
    Key stack[64]; int stack_size;                 // held keys, for mono and unison
    int keys[64]; float key_velocity[64]; int num_keys; float newest; bool arp;      // keys down on the keyboard, for the sequencer
    float last_note; bool pedal;
    int mode, last, first, count;                  // voices first..first+count-1
    Sequencer sequencer;
    Locks live;                                    // of the step that plays now
    int tag; bool notes, ready; Locks before;      // the step that is being prepared: where its values are, and if it has notes
    double seed_left;                              // SEED is pressed for as long as the note lasts
    Modulator lfo[kNumLfos]; bool restart;
    long chords;                                   // that the keys have started
    StepOffsets add;                               // from the matrix
    struct Saved { short param; float value; } saved[kNumSlots + kMaxLocks]; int num_saved;      // knobs the matrix has moved for this block
    Chain chain; ChainKnobs knobs; Out out;        // what the notes go through, with modulation and the values of the step
    Locks early[kEarly + 1]; int next_early;       // what the notes that still wait get from their step. The last place is for the arpeggiator
  };
  int SeqPrepare(int part, const PartPattern& pattern, int step, long round) override;
  void SeqFired(int part, const PartPattern& pattern, int step) override;
  unsigned char& Used(const PartPattern& p, int step) { return used_[(&p - &bank_[0]) * kMaxSteps + step]; }
  float SeqDraw(int part, int n) override { return part_[part].chain.draw(Chain::SEQ, n); }
  bool SeqTime(int part, int when, int n) override;
  void SeqNote(int part, float pitch, float velocity, double size, double early, double length, int layers) override;
  void SeqPrepared(int part) override;
  void SeqEnter(int part, int step, int fire, double length) override;
  void ArpNote(int part, bool keys, float pitch, float velocity, double size, double length, int layers) override;
  float ArpDraw(int part) override { arp_seed_ = arp_seed_ * 1664525u + 1013904223u; return float(arp_seed_ >> 8) / 16777216.0f; }
  void Resolve(int part, const PartPattern& pattern, int step, long round, bool other, Locks* to);
  ChainKnobs KnobsFor(int part, bool keys, long round, float draw);
  void RunLfos(int part);
  void KeyEvent(int part, int key, int velocity);
  void Move(int part);             // the matrix on what belongs to the whole part
  void Restore(int part);
  int MoveShared(float* saved);    // and on the effects and the master EQ, from all parts together
  float Value(int part, int source) const;
  void SetChain(int part);
  static bool IsKey(int id) { return id < kSeqId || id >= Chain::kExtraId + 2 * Chain::kSize; }      // from the keyboard, not the sequencer
  enum { kSeqId = 256 };                           // keys have 0 to 127, the arpeggiator's 128 to 255
  void KeyDown(int part, int note, float velocity);
  void KeyUp(int part, int note);
  void Control(int part, int status, int a, int b);
  void NoteOn(int part, int id, float pitch, float velocity, int layers, bool retrigger);
  void NoteOff(int part, int id);
  void PartOff(int part);
  void Start(int part, int v, Key key, float velocity, bool legato, float detune, int layers);
  int Allocate(const Part& p) const;
  void ShareVoices();
  bool Own() const { return !host_ || part_[0].params[SEQ_CLOCK] > .5f; }

  Zeroed<Part> part_;
  bool run_; double span_; float knobs_[EQ_ON - FX_DENSITY];
  Zeroed<Voice> voice_;
  Zeroed<AnalogVoice> analog_;
  Zeroed<Effects> effects_;
  OutputEq eq_;
  int owner_[kNumVoices];         // the part a voice plays for
  int key_[kNumVoices];           // which key it plays
  Locks lock_[kNumVoices];        // what a note of the sequencer has got from its step, for as long as it sounds. Played notes follow the step
  bool held_[kNumVoices];         // released, but the pedal is down
  double fired_[kNumVoices];      // a layer without a note holds a voice that was let go for this long
  uint32_t age_[kNumVoices], clock_, arp_seed_;
  std::vector<unsigned char> used_;
  std::vector<PartPattern> bank_; int now_, next_; double change_;      // the pattern that plays, and the one that takes over at `change_` quarter notes
  long round_;                    // of the step being prepared
  double free_beats_;             // time for the arpeggiator while the song stands still
  float volume_, level_[kNumVoices], send_[kNumVoices];
  int key_event_[kKeyEvents], num_events_, buttons_;
  bool host_, host_playing_; float host_bpm_; double host_beats_, own_beats_;
};

}  // namespace xxl
