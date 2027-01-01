#include "core/sequencer.h"

#include <algorithm>
#include <cmath>

#include "core/random_lines.h"

namespace xxl {

enum { SEQ_OFF, SEQ_STEPS, SEQ_RANDOM, SEQ_DRUMS };
enum { B_REST, B_UP, B_DOWN, B_FIFTH, B_ROLL2, B_ROLL3, B_ACCENT };

Sequencer::Sequencer() : random_(new RandomLines) { Init(0); }
Sequencer::~Sequencer() {}

void Sequencer::Init(int part) {
  part_ = part; mode_ = SEQ_OFF; position_ = 0; running_ = false; expected_ = 0; last_ = 0;
  for (Line& l : line_) { l.key = -1; l.part = part; l.left = 0; l.tied = false; }
  gate_[0] = gate_[1] = gate_[2] = false;
  roll_ = 0; roll_left_ = roll_gap_ = 0;
  seed_ = 0x9e3779b9u * uint32_t(part + 1);
  drums_.Init();
  random_->Init(seed_);
}

float Sequencer::Chance() {
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return float(seed_ >> 8) / 16777216.0f;
}

void Sequencer::Release(int n, NoteSink* sink) {
  Line& l = line_[n];
  if (l.key >= 0) sink->SeqOff(l.part, l.key);
  l.key = -1; l.tied = false;
}

void Sequencer::Play(int n, int offset, float pitch, float velocity, double beats, bool tie, NoteSink* sink) {
  Line& l = line_[n];
  pitch = std::max(0.0f, std::min(127.0f, pitch));
  // Keys of the sequencer have their own numbers, apart from the keyboard's 0..127.
  const int key = 128 * (1 + n + 3 * part_) + int(lrintf(pitch));
  if (!(l.tied && l.key == key)) {         // a tie to the same note just goes on
    const Line old = l;
    if (old.key == key || !old.tied) Release(n, sink);
    l.part = sink->SeqOn(part_, offset, key, pitch, velocity);
    if (old.key >= 0 && old.key != key && old.tied) sink->SeqOff(old.part, old.key);   // new note first: legato
    l.key = key;
  }
  l.left = beats; l.tied = tie;
}

// Where step n starts, in steps. Swing moves every second step later.
static double Start(long n, double swing) { return double(n) + ((n & 1) ? .5 * swing : 0.0); }
static long StepAt(double at, double swing) {
  long n = long(floor(at));
  if ((n & 1) && at < Start(n, swing)) --n;
  return n;
}
static int Mod(long n, int m) { const int r = int(n % m); return r < 0 ? r + m : r; }

void Sequencer::Steps(const float* p, double beats, bool jump, float base, NoteSink* sink) {
  const double size = DivBeats(int(p[SEQ_RATE])), swing = p[SEQ_SWING], at = beats / size;
  const long n = StepAt(at, swing);
  if (jump) last_ = at - Start(n, swing) < .1 ? n - 1 : n;
  const int step = Mod(n, std::max(1, int(p[SEQ_LENGTH])));
  position_ = step + 1;
  if (n <= last_) return;
  last_ = n;
  roll_ = 0;
  const float* s = p + STEP1_ON + step * kStepStride;
  enum { ON, NOTE, VEL, GATE, CHANCE, BRANCH };
  const int branch = s[CHANCE] > 0 && Chance() < s[CHANCE] ? int(s[BRANCH]) : -1;
  if (s[ON] < .5f || branch == B_REST) { if (line_[0].tied) Release(0, sink); return; }
  float pitch = base + s[NOTE], velocity = std::max(.01f, s[VEL]);
  if (branch == B_UP) pitch += 12;
  if (branch == B_DOWN) pitch -= 12;
  if (branch == B_FIFTH) pitch += 7;
  if (branch == B_ACCENT) velocity = 1;
  const double length = (Start(n + 1, swing) - Start(n, swing)) * size, gate = .05 + .95 * s[GATE];
  const int hits = branch == B_ROLL2 ? 2 : branch == B_ROLL3 ? 3 : 1;
  const bool tie = s[GATE] >= .995f && hits == 1;
  Play(0, 0, pitch, velocity, length / hits * std::min(gate, hits > 1 ? .8 : 1.0), tie, sink);
  roll_ = hits - 1; roll_left_ = roll_gap_ = length / hits;
  roll_pitch_ = pitch; roll_velocity_ = velocity; roll_gate_ = float(std::min(gate, .8));
}

void Sequencer::Drums(const float* p, double beats, bool jump, float base, NoteSink* sink) {
  const double size = DivBeats(int(p[SEQ_RATE])), swing = p[SEQ_SWING], at = beats / size;
  const long whole = StepAt(at, swing);
  const double from = Start(whole, swing), length = Start(whole + 1, swing) - from;
  const bool second = at - from >= .5 * length;      // the map has two steps for each step here
  const long n = 2 * whole + second;
  if (jump) last_ = (at - from) / length * 2 - second < .2 ? n - 1 : n;
  position_ = Mod(whole, 16) + 1;
  if (n <= last_) return;
  last_ = n;
  uint8_t fill[3], random[3];
  for (int i = 0; i < 3; ++i) { fill[i] = uint8_t(p[DRUM_FILL1 + i] * 255); random[i] = uint8_t(Chance() * 255.99f); }
  const int hits = drums_.Evaluate(Mod(n, 32), uint8_t(p[DRUM_X] * 255), uint8_t(p[DRUM_Y] * 255), uint8_t(p[DRUM_CHAOS] * 255), fill, random);
  for (int i = 0; i < 3; ++i) {
    if (hits >> i & 1) Play(i, i, base + 12.0f * i, hits >> (i + 3) & 1 ? 1.0f : .65f, .45 * size, false, sink);
  }
}

void Sequencer::Random(const float* p, double beats, bool jump, float base, NoteSink* sink) {
  const double size = DivBeats(int(p[SEQ_RATE]));
  RandomSettings s = { p[RND_SPREAD], p[RND_BIAS], p[RND_STEPS], p[RND_JITTER], p[RND_DEJAVU], p[RND_GATE_BIAS], p[RND_WIDTH],
                       int(p[RND_GATES]), int(p[RND_SCALE]), int(p[SEQ_LENGTH]), p[RND_RANGE] > .5f };
  bool gate[3]; float volts[3];
  const bool was[3] = { gate_[0] , gate_[1], gate_[2] };
  random_->Process(s, beats / size, jump, gate, volts);
  position_ = Mod(long(floor(beats / size)), std::max(1, int(p[SEQ_LENGTH]))) + 1;
  for (int i = 0; i < 3; ++i) {
    gate_[i] = gate[i];
    const bool used = i < int(p[RND_LINES]);
    if (used && gate[i] && (!was[i] || jump)) Play(i, 0, base + 12 * volts[i], .8f, 1e9, false, sink);
    else if (!gate[i] || !used) Release(i, sink);
  }
}

void Sequencer::Process(const float* p, bool run, double beats, double step_beats, int held, float key, NoteSink* sink) {
  const int mode = int(p[SEQ_MODE]), keys = int(p[SEQ_KEYS]);
  run = run && mode != SEQ_OFF && (keys != 2 || held > 0);
  if (!run || mode != mode_) {
    for (int i = 0; i < 3; ++i) { if (line_[i].key >= 0) Release(i, sink); gate_[i] = false; }
    roll_ = 0; position_ = 0;
  }
  const bool jump = !running_ || mode != mode_ || fabs(beats - expected_) > .05;
  running_ = run; mode_ = mode; expected_ = beats + step_beats;
  if (!run) return;

  if (mode != SEQ_RANDOM) {
    for (int i = 0; i < 3; ++i) {
      Line& l = line_[i];
      if (l.key >= 0 && !l.tied && (l.left -= step_beats) <= 0) Release(i, sink);
    }
    if (roll_ && (roll_left_ -= step_beats) <= 0) {
      --roll_; roll_left_ += roll_gap_;
      Play(0, 0, roll_pitch_, roll_velocity_ * .85f, roll_gap_ * roll_gate_, false, sink);
    }
  }
  const float base = keys && key >= 0 ? key : p[SEQ_ROOT];
  if (mode == SEQ_STEPS) Steps(p, beats, jump, base, sink);
  else if (mode == SEQ_RANDOM) Random(p, beats, jump, base, sink);
  else Drums(p, beats, jump, base, sink);
}

}  // namespace xxl
