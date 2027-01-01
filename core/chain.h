// What every note of a part goes through, from the sequencer and from the keyboard alike:
// CHANCE (does it play?), RANDOM (how far may it move?), TIMING (how loose is it?), and DEJA VU over all three.
// With CHANCE at the top and the others at zero a note comes out exactly as it went in, in the same block.
// Time is counted in quarter notes, one control block at a time.
#pragma once
#include <cstdint>

namespace xxl {

// How a branch (enum Branch) changes a note. drawn: -1..1, for B_RANDOM, which moves up to reach semitones. Returns how often it plays; 0 = not at all.
int Bend(int branch, float drawn, float reach, float root, int scale, float* pitch, float* velocity);

struct ChainKnobs {
  float chance = 1, random = 0, timing = 0, deja_vu = 0;
  int loop = 8;                          // 1..16 places that DEJA VU repeats
  int otherwise = 0;                     // what becomes of the notes that CHANCE leaves out: one of enum Branch. 0 = rest
  int root = 48, scale = 1;
  float spread = .5f, bias = .5f;        // how RANDOM is spread out, as on Marbles
  float notes = 0;                       // 0 = every note of the scale, then fewer, 1 = only octaves of the note itself
  float velocity = 0, length = 0;        // how random these are. length: only for notes with a known length
};

struct ChainSink {
  virtual ~ChainSink() {}
  // random: -1..1, a new value for every note, for the matrix. tag: as given to On.
  // slide: it takes over from a tied note.
  virtual void ChainOn(int id, float pitch, float velocity, float random, int tag, bool slide) = 0;
  virtual void ChainOff(int id) = 0;
};

class Chain {
 public:
  enum From { SEQ, KEYS };
  enum { kSize = 32, kExtraId = 8192 };      // ids from kExtraId on are made here, kSize for each source
  // size: of one step, in quarter notes. TIMING and rolls are measured with it.
  void Init(uint32_t seed);
  // The next place in the loop of the sequencer: once for every step, with or without a note.
  void Step(const ChainKnobs& k);
  // A key is about to go down. Keys that come almost together are one place in the loop, and move together. Returns how many
  // places there have been before this one. Then the key itself. length: as for Note, 0 = until Release.
  long Arrive(const ChainKnobs& k);
  void Key(const ChainKnobs& k, int id, float pitch, float velocity, double size, double length, int tag, ChainSink* sink);
  // A note of the step. early: how long before its time this is called, at least half a step x TIMING if it is to come early.
  // length: how long it sounds; 0 = until Release; negative = tied, until the next note or Untie.
  void Note(const ChainKnobs& k, int id, float pitch, float velocity, double size, double early, double length, int tag, ChainSink* sink);
  void Release(From from, int id, ChainSink* sink);
  void Untie(double wait, ChainSink* sink);      // a step without a note ends a tie
  void Process(double span, ChainSink* sink);    // one block later
  void Clear(From from, ChainSink* sink);        // the sequencer stops, or all notes off
  float draw(From from, int n) const { return Uniform(loop_[from].now, n); }      // 0..1, evenly
  // Will CHANCE leave out the first note of this step?
  bool LeavesOut(const ChainKnobs& k) const { return k.chance < 1 && draw(SEQ, 8) >= k.chance; }
  float value(From from, int n) const;           // more random values of this place, -1..1. With DEJA VU they come back together
  int dropped() const { return dropped_; }       // notes that found no room

 private:
  enum State { FREE, WAITING, SOUNDING };
  struct Entry {
    State state; From from; int in, out, tag;
    float pitch, velocity, random;
    double wait, late, left, age;      // until it starts; how much later than played; until it ends, or negative: nobody knows; since it started
    bool released, tied, moved;            // moved: by RANDOM
    int roll; double gap, roll_left, sound, hush; bool quiet;      // repeats still to come, and how long each of them sounds
  };
  struct Loop { uint32_t place[16], now; int count; float spread, bias; };
  void Next(Loop* l, const ChainKnobs& k);
  static float Uniform(uint32_t place, int n);
  void Add(const ChainKnobs& k, From from, int n, int id, float pitch, float velocity, double size, double wait, double length, int tag, ChainSink* sink);
  void Start(Entry* e, ChainSink* sink);
  void End(Entry* e, ChainSink* sink);
  bool Shared(const Entry& e) const;

  Entry entry_[2 * kSize];      // first those of the sequencer, then the keys
  Loop loop_[2];
  uint32_t seed_;
  double since_key_; int in_chord_, in_step_, dropped_; long places_;
};

}  // namespace xxl
