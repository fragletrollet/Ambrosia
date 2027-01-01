#include "core/sequencer.h"

#include <algorithm>
#include <cmath>

#include "core/random_lines.h"

namespace xxl {

enum { SEQ_OFF, SEQ_STEPS, SEQ_RANDOM, SEQ_DRUMS };
enum { ON, NOTE, VEL, GATE, CHANCE, BRANCH };          // of a step, from STEP1_ON
enum { CV1, CV2, TRIG, WHEN, EVERY };                         // and from STEP1_CV1

Sequencer::Sequencer() : lines_(new RandomLines) { Init(0); }
Sequencer::~Sequencer() {}

void Sequencer::Init(int part) {
  part_ = part; mode_ = SEQ_OFF; position_ = 0; branch_ = -1; arp_ = 0; running_ = jump_ = rate_moved_ = silent_ = false;
  expected_ = size_ = started_ = 0; last_ = last_hit_ = 0;
  for (Line& l : line_) l = { -1, part, 0, false, false, 0, 0, 0, 0, 0, 0, 0, 0 };
  gate_[0] = gate_[1] = gate_[2] = false;
  seed_ = 0x9e3779b9u * uint32_t(part + 1);
  seed2_ = 0x6c078965u * uint32_t(part + 3);
  for (float& h : history_) h = Chance(&seed2_);
  drawn_ = 0; random_ = random_before_ = uniform_ = random_note_ = random_velocity_ = random_gate_ = 0;
  for (float& s : source_) s = 0;
  seed_left_ = 0; freeze_ = steers_seed_ = false;
  drums_.Init();
  lines_->Init(seed_);
}

float Sequencer::Chance(uint32_t* seed) {
  uint32_t& s = *seed;
  s ^= s << 13; s ^= s >> 17; s ^= s << 5;
  return float(s >> 8) / 16777216.0f;
}

// A random value shaped by SPREAD and BIAS, -1..1. DEJA VU as on Marbles: towards the middle old values come back more and
// more often, in the middle the last LENGTH of them repeat, and above they come back in any order.
float Sequencer::Draw(const float* p) {
  const float again = p[RND_DEJAVU];
  const int length = std::max(1, std::min(16, int(p[SEQ_LENGTH])));
  float u = Chance(&seed2_);
  if (again > .53f && Chance(&seed2_) < (again - .5f) * 2) u = history_[(drawn_ + 16 - 1 - int(Chance(&seed2_) * length) % length) & 15];
  else if (again >= .47f || Chance(&seed2_) < again * 2) u = history_[(drawn_ + 16 - length) & 15];
  history_[drawn_ & 15] = u;
  drawn_ = (drawn_ + 1) & 15;
  uniform_ = u;
  return 2 * RandomLines::Draw(u, p[RND_SPREAD], p[RND_BIAS]) - 1;
}
float Sequencer::Also(const float* p, int n) const {
  uint32_t h = uint32_t(uniform_ * 16777216.0f) * 2654435761u + uint32_t(n + 1) * 0x85ebca6bu;
  h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
  return 2 * RandomLines::Draw(float(h >> 8) / 16777216.0f, p[RND_SPREAD], p[RND_BIAS]) - 1;
}

void Sequencer::Loosen(const float* p, int step) {
  random_note_ = random_velocity_ = random_gate_ = 0;
  for (int i = 0; i < kNumLocks; ++i) {
    const float* l = p + LOCK1_STEP + i * kLockStride;
    const int at = int(l[L_STEP]) - 1, to = int(l[L_TO]) - 1;
    if (at < 0 || at % 16 != step || (at > 15 && branch_ < 0) || l[L_RANDOM] <= 0) continue;
    if (to == STEP1_NOTE) random_note_ = l[L_RANDOM] * Also(p, 101) * (p[RND_RANGE] > .5f ? 30 : 12);
    if (to == STEP1_VEL) random_velocity_ = l[L_RANDOM] * Also(p, 102);
    if (to == STEP1_GATE) random_gate_ = l[L_RANDOM] * Also(p, 103);
  }
}

// How a branch changes a note. Returns how often it plays; 0 = not at all.
static int Bend(const float* p, int branch, float drawn, float root, float* pitch, float* velocity) {
  switch (branch) {
    case B_REST: return 0;
    case B_UP: *pitch += 12; break;
    case B_DOWN: *pitch -= 12; break;
    case B_FIFTH: *pitch += 7; break;
    case B_FIFTH_DOWN: *pitch -= 7; break;
    case B_ACCENT: *velocity = 1; break;
    case B_SOFT: *velocity *= .4f; break;
    case B_RANDOM: *pitch = RandomLines::ToScale(*pitch + drawn * (p[RND_RANGE] > .5f ? 30 : 12), root, int(p[RND_SCALE])); break;
    case B_ROLL2: return 2;
    case B_ROLL3: return 3;
    case B_ROLL4: return 4;
  }
  return 1;
}

bool Sequencer::Vary(const float* p, float chance, float* pitch, float* velocity, int* hits) {
  *hits = 1;
  int branch = int(p[KEYS_BRANCH]) - 1;
  if (branch < 0) {                      // as the step that plays now
    if (!position_) return true;
    const float* s = p + STEP1_ON + (position_ - 1) * kStepStride;
    chance *= s[CHANCE]; branch = int(s[BRANCH]);
  }
  if (chance <= 0 || Chance(&seed2_) >= chance) return true;
  *hits = Bend(p, branch, branch == B_RANDOM ? 2 * RandomLines::Draw(Chance(&seed2_), p[RND_SPREAD], p[RND_BIAS]) - 1 : 0, p[SEQ_ROOT], pitch, velocity);
  *pitch = std::max(0.0f, std::min(127.0f, *pitch));
  return *hits > 0;
}

void Sequencer::Release(int n, NoteSink* sink) {
  Line& l = line_[n];
  if (l.key >= 0) sink->SeqOff(l.part, l.key);
  l.key = -1; l.tied = false;
}

void Sequencer::Play(int n, int offset, float pitch, float shift, float velocity, double beats, bool tie, bool timed, NoteSink* sink) {
  Line& l = line_[n];
  pitch = std::max(0.0f, std::min(127.0f, pitch));
  // Keys of the sequencer have their own numbers, apart from the keyboard's 0..127.
  const int key = 128 * (1 + n + 3 * part_) + int(lrintf(pitch));
  if (!(l.tied && l.key == key)) {         // a tie to the same note just goes on
    const Line old = l;
    if (old.key == key || !old.tied) Release(n, sink);
    l.part = sink->SeqOn(part_, offset, key, pitch, shift, velocity);
    if (old.key >= 0 && old.key != key && old.tied) sink->SeqOff(old.part, old.key);   // new note first: legato
    l.key = key;
  }
  l.left = beats; l.tied = tie; l.timed = timed;
  source_[SRC_SEQ_NOTE - SRC_STEP_CV1] = (pitch - 60) / 60;
  source_[SRC_SEQ_VELOCITY - SRC_STEP_CV1] = velocity;
}

// One note of a line, through a branch.
void Sequencer::Hit(const float* p, int n, int offset, int branch, Note note, float root, NoteSink* sink) {
  const float before = note.pitch;
  const int hits = Bend(p, branch, random_, root, &note.pitch, &note.velocity);
  Line& l = line_[n];
  l.roll = 0;
  if (!hits) { Release(n, sink); return; }
  const float shift = note.pitch - before;
  const bool rolls = hits > 1;
  Play(n, offset, note.pitch, shift, note.velocity, note.size / hits * (rolls ? std::min(note.gate, .8f) : note.gate), note.tie && !rolls, note.timed || rolls, sink);
  l.roll = hits - 1; l.roll_left = l.roll_gap = note.size / hits;
  l.pitch = note.pitch; l.shift = shift; l.velocity = note.velocity; l.gate = std::min(note.gate, .8f); l.offset = offset;
}

// Where the notes start from. The chord modes walk through the keys that are held, one for every note.
float Sequencer::Base(const float* p, const StepOffsets& add, const Keys& keys) {
  const int from = int(p[SEQ_FOLLOW]);
  const bool played = keys.newest >= 0 && (from || p[SEQ_KEYS] > .5f);
  float base = played ? keys.newest : p[SEQ_ROOT];
  if (from >= 2 && keys.count) {
    int sorted[64];
    const int n = std::min(64, keys.count);
    std::copy(keys.down, keys.down + n, sorted);
    std::sort(sorted, sorted + n);
    const int i = from == 4 ? int(Chance(&seed2_) * n) : arp_ % n;
    base = float(sorted[std::min(n - 1, from == 3 ? n - 1 - i : i)]);
    ++arp_;
  }
  return base + roundf(add.transpose);
}

// Where step n starts, in steps. Swing moves every second step later.
static double Start(long n, double swing) { return double(n) + ((n & 1) ? .5 * swing : 0.0); }
static long StepAt(double at, double swing) {
  long n = long(floor(at));
  if ((n & 1) && at < Start(n, swing)) --n;
  return n;
}
static int Mod(long n, int m) { const int r = int(n % m); return r < 0 ? r + m : r; }

void Sequencer::Load(const float* p, int step) {
  source_[SRC_STEP_CV1 - SRC_STEP_CV1] = p[STEP1_CV1 + step * kLaneStride];
  source_[SRC_STEP_CV2 - SRC_STEP_CV1] = p[STEP1_CV2 + step * kLaneStride];
}
void Sequencer::Ramp(double phase, int step, int length) {
  const float x = float(std::max(0.0, std::min(1.0, phase)));
  source_[SRC_STEP_RAMP - SRC_STEP_CV1] = x;
  source_[SRC_POSITION - SRC_STEP_CV1] = (step + x) / length;
  source_[SRC_SEQ_SLIDE - SRC_STEP_CV1] = random_before_ + x * (random_ - random_before_);
}

// Step number n of the song has come, place `step` of the pattern. at: how far into it, 0..1. Returns false if it is not
// to play now: it has played already, or the song has jumped into the middle of it.
bool Sequencer::Enter(const float* p, const StepOffsets& add, long n, int step, double at, double size, NoteSink* sink) {
  if (jump_) { last_ = at < .1 ? n - 1 : n; arp_ = 0; branch_ = -1; Load(p, step); }
  // Another rate counts from another number. The step that has just played does not start again.
  else if (rate_moved_) { last_ = at < .1 && expected_ - started_ > .03 ? n - 1 : n; Load(p, step); }
  if (n <= last_) return false;
  last_ = n; started_ = expected_;
  Load(p, step);
  random_before_ = random_; random_ = Draw(p);
  source_[SRC_SEQ_RANDOM - SRC_STEP_CV1] = random_;
  source_[SRC_BRANCH - SRC_STEP_CV1] = 0;
  const int count = mode_ == SEQ_DRUMS ? 16 : std::max(1, int(p[SEQ_LENGTH]));
  Ramp(at, step, count);
  sink->SeqStep(part_, -1, false);
  const float* s = p + STEP1_ON + step * kStepStride;
  const float chance = s[CHANCE] + add.chance;
  const float* lane = p + STEP1_CV1 + step * kLaneStride;
  // By chance, every so many times round, or both. Counted from the start of the song.
  bool taken = chance > 0 && Chance(&seed_) < chance;
  if (lane[EVERY] > .5f) {
    int which, of; EveryOf(int(lane[EVERY]), &which, &of);
    taken = (taken || s[CHANCE] <= 0) && Mod(long(floor(double(n) / count)), of) == which - 1;
  }
  branch_ = taken ? int(s[BRANCH]) : -1;
  if (!taken && int(s[BRANCH]) == B_PLAY && (s[CHANCE] > 0 || lane[EVERY] > .5f)) silent_ = true; else silent_ = false;
  source_[SRC_BRANCH - SRC_STEP_CV1] = taken;
  sink->SeqStep(part_, step, taken);
  Loosen(p, step);
  const int when = int(lane[WHEN]), trig = when == 0 || (when == 1 && branch_ >= 0) || (when == 2 && branch_ < 0) ? int(lane[TRIG]) : 0;
  const float gate = std::max(0.0f, std::min(1.0f, s[GATE] + add.length + random_gate_));
  seed_left_ = trig & 1 ? size * (gate >= .995f ? 1.01 : .05 + .95 * gate) : 0;       // SEED is held as long as the note, FREEZE for the whole step
  freeze_ = trig >> 1 & 1;
  return true;
}

void Sequencer::Steps(const float* p, const StepOffsets& add, double beats, const Keys& keys, NoteSink* sink) {
  const double swing = p[SEQ_SWING], at = beats / size_;
  const long n = StepAt(at, swing);
  const double length = Start(n + 1, swing) - Start(n, swing), phase = (at - Start(n, swing)) / length;
  const int count = std::max(1, int(p[SEQ_LENGTH])), step = Mod(n, count);
  position_ = step + 1;
  Ramp(phase, step, count);
  if (!Enter(p, add, n, step, phase, length * size_, sink)) return;
  const float* s = p + STEP1_ON + step * kStepStride;
  if (s[ON] < .5f || branch_ == B_REST || silent_) { line_[0].roll = 0; if (line_[0].tied) Release(0, sink); return; }
  const float base = Base(p, add, keys), gate = std::max(0.0f, std::min(1.0f, s[GATE] + add.length + random_gate_));
  const float pitch = base + s[NOTE];
  const Note note = { random_note_ ? RandomLines::ToScale(pitch + random_note_, base, int(p[RND_SCALE])) : pitch, std::max(.01f, std::min(1.0f, s[VEL] + add.velocity + random_velocity_)), length * size_, float(.05 + .95 * gate), gate >= .995f, true };
  Hit(p, 0, 0, branch_, note, base, sink);
}

void Sequencer::Drums(const float* p, const StepOffsets& add, double beats, const Keys& keys, NoteSink* sink) {
  const double swing = p[SEQ_SWING], at = beats / size_;
  const long whole = StepAt(at, swing);
  const double length = Start(whole + 1, swing) - Start(whole, swing), phase = (at - Start(whole, swing)) / length;
  const bool second = phase >= .5;                   // the map has two steps for each step here
  const int step = Mod(whole, 16);
  position_ = step + 1;
  Ramp(phase, step, 16);
  const long n = 2 * whole + second;
  const double half = phase * 2 - second;
  if (!second) {                       // the lanes and the branch belong to the whole step
    if (Enter(p, add, whole, step, .5 * half, length * size_, sink)) last_hit_ = n - 1; else if (jump_ || rate_moved_) last_hit_ = n;
  }
  else if (jump_ || rate_moved_) {
    last_ = whole; last_hit_ = jump_ && half < .2 ? n - 1 : n; branch_ = -1;
    Load(p, step);
  }
  if (n <= last_hit_) return;
  last_hit_ = n;
  uint8_t fill[3], random[3];
  for (int i = 0; i < 3; ++i) { fill[i] = uint8_t(p[DRUM_FILL1 + i] * 255); random[i] = uint8_t(Chance(&seed_) * 255.99f); }
  const int hits = drums_.Evaluate(Mod(n, 32), uint8_t(p[DRUM_X] * 255), uint8_t(p[DRUM_Y] * 255), uint8_t(p[DRUM_CHAOS] * 255), fill, random);
  const float base = (p[SEQ_KEYS] > .5f || p[SEQ_FOLLOW] > .5f) && keys.newest >= 0 ? keys.newest : p[SEQ_ROOT];
  const int branch = p[SEQ_BRANCH] > .5f ? branch_ : -1;
  for (int i = 0; i < 3; ++i) {
    if (!(hits >> i & 1) || (silent_ && p[SEQ_BRANCH] > .5f)) continue;
    const float velocity = std::max(.01f, std::min(1.0f, (hits >> (i + 3) & 1 ? 1.0f : .65f) + add.velocity + random_velocity_));
    const Note note = { base + 12.0f * i + roundf(add.transpose) + roundf(random_note_), velocity, .5 * size_, .9f, false, true };
    Hit(p, i, i, branch, note, base, sink);
  }
}

void Sequencer::Random(const float* p, const StepOffsets& add, double beats, double step_beats, const Keys& keys, NoteSink* sink) {
  const double at = beats / size_;
  const long n = long(floor(at));
  const int count = std::max(1, int(p[SEQ_LENGTH])), step = Mod(n, count);
  position_ = step + 1;
  Ramp(at - double(n), step, count);
  Enter(p, add, n, step, at - double(n), size_, sink);
  const RandomSettings s = { p[RND_SPREAD], p[RND_BIAS], p[RND_STEPS], p[RND_JITTER], p[RND_DEJAVU], p[RND_GATE_BIAS], p[RND_WIDTH],
                             int(p[RND_GATES]), int(p[RND_SCALE]), count, p[RND_RANGE] > .5f };
  bool gate[3]; float volts[3];
  const bool was[3] = { gate_[0] , gate_[1], gate_[2] };
  lines_->Process(s, at, step_beats / size_, jump_, gate, volts);
  const int branch = p[SEQ_BRANCH] > .5f ? branch_ : -1;
  for (int i = 0; i < 3; ++i) {
    gate_[i] = gate[i];
    const bool used = i < int(p[RND_LINES]);
    if (used && gate[i] && (!was[i] || jump_) && !(silent_ && p[SEQ_BRANCH] > .5f)) {
      const float base = Base(p, add, keys);
      const Note note = { base + 12 * volts[i], std::max(.01f, std::min(1.0f, .8f + add.velocity + random_velocity_)), size_, .8f, false, false };
      Hit(p, i, 0, branch, note, base, sink);
    }
    else if (!used || (!gate[i] && !line_[i].timed)) { line_[i].roll = 0; Release(i, sink); }
  }
}

void Sequencer::Process(const float* p, const StepOffsets& add, bool run, double beats, double step_beats, const Keys& keys, NoteSink* sink) {
  const int mode = int(p[SEQ_MODE]);
  run = run && mode != SEQ_OFF && (int(p[SEQ_KEYS]) != 2 || keys.count > 0);
  if (!run || mode != mode_) {
    for (int i = 0; i < 3; ++i) { if (line_[i].key >= 0) Release(i, sink); line_[i].roll = 0; gate_[i] = false; }
    position_ = 0; branch_ = -1;
    if (running_ || mode != mode_) for (float& s : source_) s = 0;
    seed_left_ = 0; freeze_ = steers_seed_ = false;
  }
  jump_ = !running_ || mode != mode_ || fabs(beats - expected_) > .05;
  running_ = run; mode_ = mode;
  if (!run) return;
  expected_ = beats;                     // Enter needs to know the time
  const double size = DivBeats(int(p[SEQ_RATE]));
  rate_moved_ = !jump_ && size != size_;
  size_ = size;

  for (int i = 0; i < 3; ++i) {
    Line& l = line_[i];
    if (l.timed && l.key >= 0 && !l.tied && (l.left -= step_beats) <= 0) Release(i, sink);
  }
  for (int i = 0; i < 3; ++i) {
    Line& l = line_[i];
    if (!l.roll || (l.roll_left -= step_beats) > 0) continue;
    --l.roll; l.roll_left += l.roll_gap;
    Play(i, l.offset, l.pitch, l.shift, l.velocity * .85f, l.roll_gap * l.gate, false, true, sink);
  }
  if (seed_left_ > 0) seed_left_ -= step_beats;
  steers_seed_ = false;
  const int count = mode == SEQ_DRUMS ? 16 : std::max(1, int(p[SEQ_LENGTH]));
  for (int i = 0; i < count; ++i) steers_seed_ |= int(p[STEP1_TRIG + i * kLaneStride]) & 1;

  if (mode == SEQ_STEPS) Steps(p, add, beats, keys, sink);
  else if (mode == SEQ_RANDOM) Random(p, add, beats, step_beats, keys, sink);
  else Drums(p, add, beats, keys, sink);
  source_[SRC_STEP_GATE - SRC_STEP_CV1] = line_[0].key >= 0 || line_[1].key >= 0 || line_[2].key >= 0;
  expected_ = beats + step_beats;
}

}  // namespace xxl
