#include "core/sequencer.h"

#include <algorithm>
#include <cmath>

namespace xxl {

// Numbers of the draws of a step. The notes of the chain have those from 8 on, the locks those from 1000.
enum { DRAW_WHEN = 2, DRAW_FILL = 3, DRAW_SHAKE = 4, DRAW_WALK = 7 };

void Sequencer::Init(int part) {
  part_ = part; position_ = walk_ = 0; running_ = false; expected_ = 0; size_ = .25; entered_ = prepared_ = 0;
  fire_ = 0; length_ = 0; taken_ = false; next_random_ = random_ = random_before_ = 0;
  next_arp_ = step_arp_ = key_arp_ = Arp();
  for (float& s : source_) s = 0;
  drums_.Init();
}

// Where step n starts, in steps. Swing moves every second step later.
static double Begin(long n, double swing) { return double(n) + ((n & 1) ? .5 * swing : 0.0); }
static long StepAt(double at, double swing) {
  long n = long(floor(at));
  if ((n & 1) && at < Begin(n, swing)) --n;
  return n;
}
static int Mod(long n, int m) { const int r = int(n % m); return r < 0 ? r + m : r; }
static long Round(long n, int m) { return (n - Mod(n, m)) / m; }

// Where the notes start from. The chord modes walk through the keys that are held, one for every note.
float Sequencer::Base(const float* p, const StepOffsets& add, const Keys& keys, Conductor* out) {
  const int from = int(p[SEQ_FOLLOW]);
  const bool played = keys.newest >= 0 && (from || p[SEQ_KEYS] > .5f);
  float base = played ? keys.newest : p[SEQ_ROOT];
  if (from >= 2 && keys.count) {
    int sorted[64];
    const int n = std::min(64, keys.count);
    std::copy(keys.down, keys.down + n, sorted);
    std::sort(sorted, sorted + n);
    const int i = from == 4 ? int(out->SeqDraw(part_, DRAW_WALK) * n) : walk_ % n;
    base = float(sorted[std::min(n - 1, from == 3 ? n - 1 - i : i)]);
    ++walk_;
  }
  return base + roundf(add.transpose);
}

static float Limit(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }

void Sequencer::Prepare(const float* p, const StepOffsets& add, const PartPattern& pattern, long n, double early, double span, const Keys& keys, Conductor* out) {
  prepared_ = n; fire_ = 0; taken_ = false; next_arp_ = Arp(); length_ = .5 * size_;
  const int step = Mod(n, pattern.length);
  const PatternStep& s = pattern.step[step];
  // Its own CVs already count for its notes, while the step before it still has the other ones.
  float* const cv = source_ + SRC_STEP_CV1 - SRC_STEP_CV1, *const cv2 = source_ + SRC_STEP_CV2 - SRC_STEP_CV1;
  const float before = *cv, before2 = *cv2;
  *cv = s.cv[0]; *cv2 = s.cv[1];
  const int armed = out->SeqPrepare(part_, pattern, step, Round(n, pattern.length));
  skipped_ = armed < 0;
  if (skipped_) { *cv = before; *cv2 = before2; }
  next_random_ = 2 * out->SeqDraw(part_, 0) - 1;
  const double swing = p[SEQ_SWING], length = (Begin(n + 1, swing) - Begin(n, swing)) * size_;
  // Notes that wait are counted down in this very block already.
  auto Wait = [&](double t) { return t > 0 ? t + span : 0.0; };
  const bool silent = int(p[SEQ_KEYS]) == 2 && !keys.count;
  if (skipped_) {}
  else if (s.bits) {
    const bool play = out->SeqTime(part_, s.when, DRAW_WHEN);
    taken_ = play && s.when;
    const int layers = armed >> 1;
    // Shorter than a step is a part of this step, also with swing.
    const double l = s.length == kTie ? -1 : std::max(.05, double(s.length + add.length)), time = l < 0 ? -1 : l <= 1 ? l * length : l * size_;
    length_ = l < 0 ? length : time;
    if (play && !(s.bits & T_NOTE && silent)) out->SeqFired(part_, pattern, step);
    if (play && !(s.bits & T_NOTE)) fire_ = layers;
    if (play && (s.bits & T_NOTE) && !silent) {
      const float base = Base(p, add, keys, out), velocity = Limit(s.velocity + add.velocity, .01f, 1);
      int note[4] = { int(lrintf(base)) + s.note }, count = 1;
      for (int c : s.chord) if (c) note[count++] = note[0] + c;
      if (p[ARP_MODE] > .5f && out->SeqTime(part_, int(p[ARP_WHEN]), DRAW_WHEN)) {
        next_arp_.on = true; next_arp_.count = count; std::copy(note, note + count, next_arp_.note);
        next_arp_.velocity = velocity; next_arp_.end = l < 0 ? 1e18 : time; next_arp_.layers = layers;
      }
      else for (int i = 0; i < count; ++i) out->SeqNote(part_, Limit(float(note[i]), 0, 127), velocity, size_, Wait(early + .01 * s.micro * size_), time, layers);
    }
  }
  // FILL: hits of one drum of the map, or coin tosses, where there is no step. The map has two places for each step.
  else if (!silent && p[SEQ_FILL] > 0 && out->SeqTime(part_, int(p[SEQ_FILL_WHEN]), DRAW_WHEN)) {
    const int line = int(p[SEQ_FILL_LINE]);
    int from = step;                       // at the pitch of the last note before it
    for (int i = 0; i < pattern.length && !(pattern.step[from].bits & T_NOTE); ++i) from = (from + pattern.length - 1) % pattern.length;
    const float pitch = Limit(Base(p, add, keys, out) + (pattern.step[from].bits & T_NOTE ? pattern.step[from].note : 0), 0, 127);
    if (line == DRUM_COIN) {
      if (out->SeqDraw(part_, DRAW_FILL) < p[SEQ_FILL]) out->SeqNote(part_, pitch, Limit(.8f + add.velocity, .01f, 1), size_, Wait(early), .5 * length, T_ALL >> 1);
    } else {
      const uint8_t fill[3] = { uint8_t(p[SEQ_FILL] * 255), uint8_t(p[SEQ_FILL] * 255), uint8_t(p[SEQ_FILL] * 255) };
      uint8_t shake[3]; for (int i = 0; i < 3; ++i) shake[i] = uint8_t(out->SeqDraw(part_, DRAW_SHAKE + i) * 255.99f);
      for (int half = 0; half < 2; ++half) {
        const int hits = drums_.Evaluate(Mod(2 * n + half, 32), uint8_t(p[DRUM_X] * 255), uint8_t(p[DRUM_Y] * 255), uint8_t(p[DRUM_CHAOS] * 255), fill, shake);
        if (hits >> line & 1) out->SeqNote(part_, pitch, Limit((hits >> (line + 3) & 1 ? 1.0f : .65f) + add.velocity, .01f, 1), size_, Wait(early + .5 * half * length), .45 * size_, T_ALL >> 1);
      }
    }
  }
  *cv = before; *cv2 = before2;
  out->SeqPrepared(part_);
}

void Sequencer::Enter(const PartPattern& pattern, long n, double at, bool play, Conductor* out) {
  const int step = Mod(n, pattern.length);
  entered_ = n;
  const bool skipped = play && skipped_;
  if (!skipped) { source_[SRC_STEP_CV1 - SRC_STEP_CV1] = pattern.step[step].cv[0]; source_[SRC_STEP_CV2 - SRC_STEP_CV1] = pattern.step[step].cv[1]; }
  if (!play) return;
  random_before_ = random_; random_ = next_random_;
  source_[SRC_SEQ_RANDOM - SRC_STEP_CV1] = random_;
  source_[SRC_BRANCH - SRC_STEP_CV1] = taken_;
  if (next_arp_.on) { step_arp_ = next_arp_; step_arp_.next = at; step_arp_.end += at; next_arp_.on = false; }
  else if (!skipped && pattern.step[step].bits & T_NOTE) step_arp_.on = false;
  out->SeqEnter(part_, step, fire_, length_);
}

void Sequencer::Arpeggio(const float* p, Arp* a, double beats, double span, Conductor* out) {
  if (beats >= a->end - 1e-9) { a->on = false; return; }
  if (beats < a->next - 1e-9) return;
  const double size = DivBeats(int(p[ARP_SPEED]));
  const int mode = int(p[ARP_MODE]), octaves = int(p[ARP_RANGE]);
  int note[16]; const int n = a->count, all = n * octaves;
  std::copy(a->note, a->note + n, note);
  if (mode != ARP_PLAYED) std::sort(note, note + n);
  if (mode != ARP_OFF && n) {
    int i = a->at++;
    if (mode == ARP_RANDOM) i = std::min(all - 1, int(out->ArpDraw(part_) * all));
    else if (mode == ARP_UP_DOWN && all > 1) { i %= 2 * all - 2; if (i >= all) i = 2 * all - 2 - i; }
    else i %= all;
    if (mode == ARP_DOWN) i = all - 1 - i;
    const float pitch = Limit(float(note[i % n] + 12 * (i / n)), 0, 127);
    out->ArpNote(part_, a->keys, pitch, a->velocity, size, .5 * size, a->layers);
    source_[SRC_SEQ_NOTE - SRC_STEP_CV1] = (pitch - 60) / 60; source_[SRC_SEQ_VELOCITY - SRC_STEP_CV1] = a->velocity;
  }
  a->next += size;
  if (a->next < beats) a->next = beats + size;
}

void Sequencer::Process(const float* p, const StepOffsets& add, const PartPattern& now, const PartPattern& next, double change, bool run, double beats, double span, const Keys& keys, Conductor* out) {
  auto At = [&](double start) -> const PartPattern& { return start >= change - 1e-6 ? next : now; };
  const PartPattern& pattern = At(beats);
  const bool jump = run && (!running_ || fabs(beats - expected_) > .05);
  if (!run && running_) { for (int i = 0; i < SRC_LFO1 - SRC_STEP_CV1; ++i) source_[i] = 0; position_ = 0; step_arp_.on = false; }
  if (jump) { step_arp_.on = false; key_arp_.next = ceil(beats / DivBeats(int(p[ARP_SPEED])) - .05) * DivBeats(int(p[ARP_SPEED])); walk_ = 0; }
  const double size = DivBeats(pattern.rate);
  const bool moved = run && !jump && size != size_;
  size_ = size;
  if (run) {
    const double swing = p[SEQ_SWING], at = beats / size_ + 1e-9;
    const long n = StepAt(at, swing);
    const double length = Begin(n + 1, swing) - Begin(n, swing), phase = Limit(float((at - Begin(n, swing)) / length), 0, 1);
    if (jump || moved) {
      prepared_ = n - 1;
      entered_ = phase < .1 ? n - 1 : n;      // a song that jumps into the middle of a step waits for the next one
      if (entered_ == n) Enter(pattern, n, beats, false, out);
    }
    if (n > entered_) {
      if (prepared_ != n) Prepare(p, add, pattern, n, 0, span, keys, out);
      Enter(pattern, n, beats, true, out);
    }
    // The next one ahead of time, if its notes may come early.
    const long m = n + 1;
    const double start = Begin(m, swing) * size_;
    const PartPattern& later = At(start);
    if (prepared_ != m && start - beats <= .5 * size_ + 1e-9) {
      const int step = Mod(m, later.length), micro = later.step[step].micro;
      const double lead = std::max(.5 * (later.Find(step, CHAIN_TIMING) >= 0 ? 1.0 : double(p[CHAIN_TIMING])), micro < 0 ? -.01 * micro + .5 * p[CHAIN_TIMING] : 0.0) * size_;
      if (lead > 0 && start - beats <= lead) Prepare(p, add, later, m, start - beats, span, keys, out);
    }
    const int step = Mod(n, pattern.length);
    position_ = step + 1;
    source_[SRC_STEP_RAMP - SRC_STEP_CV1] = float(phase);
    source_[SRC_POSITION - SRC_STEP_CV1] = float(step + phase) / pattern.length;
    source_[SRC_SEQ_SLIDE - SRC_STEP_CV1] = random_before_ + float(phase) * (random_ - random_before_);
  }
  // Keys for the arpeggiator: with a song they keep to its time, otherwise the first key starts it.
  if (keys.arp && keys.count) {
    Arp& a = key_arp_;
    const double speed = DivBeats(int(p[ARP_SPEED]));
    if (!a.on || run != running_) { a.next = run ? ceil(beats / speed - .05) * speed : beats; if (!a.on) a.at = 0; a.on = true; }
    else if (!run && fabs(beats - expected_) > .05) a.next += beats - expected_;
    a.keys = true; a.end = 1e18; a.layers = T_ALL >> 1;
    a.count = std::min(16, keys.count);
    std::copy(keys.down, keys.down + a.count, a.note);
    a.velocity = keys.velocity[0];
    Arpeggio(p, &a, beats, span, out);
  }
  else key_arp_.on = false;
  if (step_arp_.on) Arpeggio(p, &step_arp_, beats, span, out);
  running_ = run;
  expected_ = beats + span;
}

}  // namespace xxl
