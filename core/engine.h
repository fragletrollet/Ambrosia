// The whole instrument: 16 voices shared by 8 parts, sequencers, buses, effects and output equaliser. 48 kHz inside.
#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "core/chain.h"
#include "core/effects.h"
#include "core/frames.h"
#include "core/zeroed.h"
#include "core/modulation.h"
#include "core/motion.h"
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
  float* params(int part) { part_[part].planned = false; if (away_) { away_->frames.Changed(part); return away_->here[part]; } return part_[part].params; }      // ask again for every change
  // The steps, for the sequencer. They may be changed between two blocks of sound. Which pattern plays: PATTERN of part 1.
  PartPattern& pattern(int pattern, int part) { return bank_[pattern * kNumParts + part]; }
  // Another pattern in place of an old one. One-shots that are new are armed, and the others stay as they are.
  void SetPattern(int pattern, int part, const PartPattern& p);
  void Arm(int pattern, int part, int first, int count);      // the one-shots of these steps
  // The banks for CLEAN oscillators, or null: all of them play as Plaits does. The banks must stay where they are until the
  // next set has been given and one block has sounded.
  void SetWaves(const WaveSet* set);
  // The recordings for RADIO, or null: silence. They must stay where they are until the next set has been given.
  void SetStations(const StationSet* set);
  void SetPianos(const PianoSet* set) { pianos_ = set; for (int i = 0; i < kNumParts; ++i) part_[i].shared.piano = set; }      // it must stay where it is. BuiltInPianos()
  bool wants_pianos() const { return wants_pianos_; }      // somebody plays PIANO and there is none
  // On the way to another state of the whole instrument: see core/frames.h. Everything it takes is in here: where it goes, and a
  // second inside for every voice and for the effects. Made outside the sound thread.
  struct Away {
    There there; Frames frames;
    Zeroed<Voice> twin; Zeroed<Effects> effects;      // two
    float here[kNumParts][NUM_PARAMS];               // the parameters as they are set. Those of the parts are what sounds
    struct Kept { float x; bool two; float q[2][NUM_PARAMS]; MatrixPlan plan[2]; } kept[kNumParts];      // the last that was worked out
    float at[kMaxVoices], ratio[2][kMaxVoices], lean[kMaxVoices]; unsigned char fresh[kMaxVoices];
    float q[NUM_PARAMS]; Shared shared; bool seen[kNumParts]; float x[kNumParts]; long stamp[2][kNumParts]; int of[2], counts[kNumParts];
    unsigned char side[kNumParts] = { 0 }, from[kNumParts][128] = { { 0 } }; int playing = -1;      // which end the step, its notes and the note that starts come from
    signed char origin[kMaxVoices]; float pitch[kMaxVoices], begun[kMaxVoices];      // by voice. origin -1: a key
    Away() : twin(kMaxVoices), effects(2) { for (int i = 0; i < kMaxVoices; ++i) { twin[i].Init(i); at[i] = lean[i] = 0; origin[i] = -1; ratio[0][i] = ratio[1][i] = 1; fresh[i] = 2; } effects[0].Init(); effects[1].Init(true); }
  };
  // Null: stays here. A new one every time it has been null. It must stay where it is until the next one, or null, has been given. A new `there` in the same one: say so with ThereChanged.
  void SetAway(Away* a);
  void ThereChanged() { if (away_) away_->frames.AllChanged(); }
  float frame() const { return frame_; }           // where the instrument is now, with modulation
  void ArmAll() { std::fill(used_.begin(), used_.end(), (unsigned char)0); }
  int used(int pattern, int part, int step) const { if (away_ && pattern == now_) pattern = kNumPatterns; return used_[(pattern * kNumParts + part) * kMaxSteps + step]; }      // T_AMP and so on: one-shots that have fired
  int playing_pattern() const { return now_; }
  void Midi(const uint8_t* data, int size);
  // The song position of the music program. valid = false: there is none, the sequencer uses its own clock.
  void SetHost(bool valid, float bpm, double beats, bool playing);
  void Render(float* left, float* right);          // kBlock samples
  // The two halves of Render that the controller of the instrument needs: it makes no sound. Every 250 microseconds
  // Control, then MoveEffects, which leaves the effects and the master EQ as they are to be in params(0) until Done.
  void Control();
  int MoveEffects();                               // returns who plays SEED of the first effect: -1 = nobody, otherwise 0 or 1
  void Done();
  void AllNotesOff();

  int Sounding() const;                            // how many
  int SoundingMask() const;                        // bit n = voice n+1, for the panel's lights. Voice 17 shines with voice 1
  int position(int part) const { return part_[part].sequencer.position(); }
  float lfo(int part, int i) { return part_[part].sequencer.lfos()[i]; }      // where LFO i + 1 is now
  int buttons() const { return buttons_; }         // what the sequencers press: bit 0 SEED, bit 1 FREEZE, and bits 2 and 3 those of the second effect
  // The latest keys, for recording: see KeyEvent.
  enum { kKeyEvents = 8 };
  int key_event(int i) const { return key_event_[i]; }

  void (*watch)(int part, int id, float pitch, float velocity, int layers) = nullptr;      // for tests: a note starts, ends (layers -1) or fires without a note (id -1)

 private:
  // The knobs for which a step has its own value, worked out when the step comes.
  enum { kMaxLocks = 16, kEarly = 16 };
  struct Locks { int count; int layers; struct { short param; float value; } at[kMaxLocks]; };
  struct Key { int id; float pitch; };
  static uint32_t OwnDepths(const Locks& own, MatrixPlan* m, float* normal);
  struct Out : ChainSink {                         // the end of the chain of a part: its voices
    Engine* engine; int part;
    void ChainOn(int id, float pitch, float velocity, float random, int tag, bool slide) override;
    void ChainOff(int id) override { if (engine->watch) engine->watch(part, id, 0, 0, -1); engine->NoteOff(part, id); }
  };
  struct Part {
    float params[NUM_PARAMS];                      // shared parameters are used from part 1 only
    float spare[2];                                   // what follows stays at a multiple of 16 bytes from where it was, see Voice::wish_
    Shared shared; bool planned;                   // false: shared.matrix is out of date
    Key stack[64]; int stack_size;                 // held keys, for mono and unison
    int keys[64]; float key_velocity[64]; int num_keys; float newest; bool arp;      // keys down on the keyboard, for the sequencer
    float last_note; bool pedal;
    int mode, last, first, single, count;          // voices first..first+single-1, and with 32 the same again sixteen higher: VoiceAt
    Sequencer sequencer;
    Locks live;                                    // of the step that plays now
    int tag; bool notes, ready; Locks before;      // the step that is being prepared: where its values are, and if it has notes
    double seed_left, seed_left2;                              // SEED is pressed for as long as the note lasts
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
  float RunMotion(int part, int lfo, int type);
  void KeyEvent(int part, int key, int velocity);
  void Move(int part);             // the matrix on what belongs to the whole part
  void Restore(int part);
  int MoveShared(float* saved);    // and on the effects and the master EQ, from all parts together
  static float DepthOf(const Part& p, const MatrixPlan::Row& r);
  float Value(int part, int source) const;
  void Depths(int part, float* depth) const;
  void Radios();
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

  Motion motion_[kNumParts][kNumLfos];             // what the LFOs are if they are not a wave
  Zeroed<Part> part_;
  WaveSet waves_;
  const PianoSet* pianos_ = nullptr; Tape tape_; bool wants_pianos_ = false;
  StationSet stations_; Radio radio_[kNumRadios]; RadioKnobs radio_knobs_[kNumRadios]; float radio_out_[kNumRadios][kBlock];
  bool run_; double span_; enum { kFxKnobs = EQ_ON - FX_DENSITY, kFx2Knobs = FX_INTO + 1 - FX2_DENSITY }; float knobs_[kFxKnobs + kFx2Knobs]; int seed2_ = -1;
  Zeroed<Voice> voice_;
  Zeroed<AnalogVoice> analog_;
  // FRAMES. Every voice has a second inside, which plays the sound of there while the two cannot be one.
  Away* away_ = nullptr; float frame_ = 0, dry_[2] = { 1, 1 };
  void Travel(); void TravelSteps();
  float FrameOf(int v) const;
  const Away::Kept& SidesOf(int part, float x);
  void RenderBoth(int v, const Locks& own, ToAnalog* x);
  void Off(int v) { voice_[v].NoteOff(); if (away_) away_->twin[v].NoteOff(); }
  bool Active(int v) const { return voice_[v].active() || (away_ && away_->twin[v].active()); }
  // The steps that play: those that are set, or what has become of them on the way. Behind the patterns in the same list.
  PartPattern& Playing(int next, int k) { return away_ ? bank_[(kNumPatterns + next) * kNumParts + k] : pattern(next ? next_ : now_, k); }
  Zeroed<Effects> effects_;       // two
  // Who sends where, see core/two_effects.cc. The sends of a part and the way from the first effect into the second move within 10 ms.
  enum { TO_MIX = 2 };      // or 0 or 1: a slot
  struct Ways { int to[kNumParts]; float part[kNumParts][2], from[kNumParts][2]; int first, next; float into, into_from; bool chained, set; } ways_;
  float second_[NUM_PARAMS];      // the knobs of the second effect, in the places of the first
  void Route(); void MoveWays();
  void RunEffect(int slot, int seed, float* l, float* r);
  void SendBoth(int part, int v, float step, const float* l, const float* r, float* left, float* right, float bus[2][2][kBlock]);
  void RunBoth(int seed, float bus[2][2][kBlock], float* left, float* right);
  void HearNote(int part, float pitch);
  bool Simple(int k) const { return ways_.from[k][0] == 1 && ways_.part[k][0] == 1; }      // all of it goes to the first one
  OutputEq eq_;
  int all_, voices_;              // how many there are now, and how many places for them: 16 or 32
  void Begin(int voice);
  static int VoiceAt(const Part& p, int i) { return i < p.single ? p.first + i : kNumVoices + p.first + i - p.single; }
  int owner_[kMaxVoices];         // the part a voice plays for
  int key_[kMaxVoices];           // which key it plays
  Locks lock_[kMaxVoices];        // what a note of the sequencer has got from its step, for as long as it sounds. Played notes follow the step
  bool held_[kMaxVoices];         // released, but the pedal is down
  double fired_[kMaxVoices];      // a layer without a note holds a voice that was let go for this long
  uint32_t age_[kMaxVoices], clock_, arp_seed_;
  std::vector<unsigned char> used_;
  std::vector<PartPattern> bank_; int now_, next_; double change_;      // the pattern that plays, and the one that takes over at `change_` quarter notes
  long round_;                    // of the step being prepared
  double free_beats_;             // time for the arpeggiator while the song stands still
  float volume_, level_[kMaxVoices], send_[kMaxVoices];
  int key_event_[kKeyEvents], num_events_, buttons_;
  bool host_, host_playing_; float host_bpm_; double host_beats_, own_beats_;
};

}  // namespace xxl
