// The sequencer of one part: sixteen steps with a branch each, random notes, or drums.
// Position comes from outside in quarter notes, so it follows a song that loops or jumps.
#pragma once
#include <cstdint>
#include <memory>

#include "core/gpl/drum_map.h"
#include "core/params.h"

namespace xxl {

struct NoteSink {
  virtual ~NoteSink() {}
  // offset: 0 = the sequencer's own part, 1 and 2 = the parts after it. Returns the part that got the note.
  virtual int SeqOn(int part, int offset, int key, float pitch, float velocity) = 0;
  virtual void SeqOff(int part, int key) = 0;
};

class RandomLines;    // the random generators with their state

class Sequencer {
 public:
  Sequencer();
  ~Sequencer();
  void Init(int part);
  // One control block. held: keys down, key: the newest one or -1.
  void Process(const float* p, bool run, double beats, double step_beats, int held, float key, NoteSink* sink);
  int position() const { return position_; }     // 1..16, 0 = stopped

 private:
  struct Line { int key, part; double left; bool tied; };
  void Play(int line, int offset, float pitch, float velocity, double beats, bool tie, NoteSink* sink);
  void Release(int line, NoteSink* sink);
  void Steps(const float* p, double beats, bool jump, float base, NoteSink* sink);
  void Drums(const float* p, double beats, bool jump, float base, NoteSink* sink);
  void Random(const float* p, double beats, bool jump, float base, NoteSink* sink);
  float Chance();

  int part_, mode_, position_;
  bool running_;
  double expected_;
  long last_;
  Line line_[3];
  bool gate_[3];
  int roll_; double roll_left_, roll_gap_; float roll_pitch_, roll_velocity_, roll_gate_;
  uint32_t seed_;
  DrumMap drums_;
  std::unique_ptr<RandomLines> random_;
};

}  // namespace xxl
