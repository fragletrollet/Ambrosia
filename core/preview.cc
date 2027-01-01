#include "core/preview.h"

#include <algorithm>
#include <cmath>

#include "core/chain.h"
#include "core/sequencer.h"

namespace xxl {

namespace {

struct Player : Conductor, ChainSink {
  float p[NUM_PARAMS], before[NUM_PARAMS];
  Chain chain;
  PreviewNote* notes; int id[128], size, count = 0, first;
  double now = 0, step;

  ChainKnobs Knobs() const {
    return { p[CHAIN_CHANCE], p[CHAIN_RANDOM], p[CHAIN_TIMING], p[RND_DEJAVU], int(p[CHAIN_LOOP]), int(p[CHAIN_ELSE]), int(p[SEQ_ROOT]), int(p[RND_SCALE]),
             p[RND_SPREAD], p[RND_BIAS], p[CHAIN_NOTES], p[CHAIN_VELOCITY], p[CHAIN_LENGTH] };
  }
  ChainKnobs ForSteps() const { return int(p[CHAIN_FOR]) == 1 ? ChainKnobs() : Knobs(); }

  int SeqPrepare(int, const PartPattern& pattern, int at, long) override {
    std::copy(p, p + NUM_PARAMS, before);
    chain.Step(Knobs());
    for (int i = 0; i < pattern.num_locks; ++i) {
      const PatternLock& l = pattern.lock[i];
      if (l.step == at && l.value >= 0 && l.when < W_ELSE) p[l.to] = LockedValue(l.to, l.value);
    }
    return pattern.step[at].bits & T_TRIGS;
  }
  void SeqFired(int, const PartPattern&, int) override {}
  float SeqDraw(int, int n) override { return chain.draw(Chain::SEQ, n); }
  bool SeqTime(int, int, int) override { return true; }
  void SeqNote(int, float pitch, float velocity, double length, double early, double lasts, int) override {
    chain.Note(ForSteps(), int(lrintf(pitch)), pitch, velocity, length, early, lasts, 0, this);
  }
  void SeqPrepared(int) override { std::copy(before, before + NUM_PARAMS, p); }
  void SeqEnter(int, int, int, double) override {}
  void ArpNote(int, bool, float, float, double, double, int) override {}
  float ArpDraw(int) override { return 0; }

  void ChainOn(int n, float pitch, float velocity, float, int, bool) override {
    ChainOff(n);
    if (count == size) return;
    id[count] = n; notes[count++] = { float(now / step - first), -1, pitch - p[SEQ_ROOT], velocity };
  }
  void ChainOff(int n) override { for (int i = 0; i < count; ++i) if (notes[i].length < 0 && id[i] == n) notes[i].length = float(now / step - first) - notes[i].start; }
};

}  // namespace

int Preview(const float* q, const PartPattern& pattern, int first, float span, PreviewNote* notes, int size) {
  Player a;
  std::copy(q, q + NUM_PARAMS, a.p);
  a.p[SEQ_KEYS] = a.p[SEQ_FOLLOW] = a.p[ARP_MODE] = 0;
  a.chain.Init(5); a.notes = notes; a.size = std::min(size, 128); a.first = first; a.step = DivBeats(pattern.rate);
  Sequencer s; s.Init(0);
  enum { kParts = 48 };      // of a step
  const double tick = a.step / kParts;
  const int end = int((first + span) * kParts);
  for (int i = 0; i < end; ++i) {
    a.now = i * tick;
    a.chain.Process(tick, &a);
    s.Process(a.p, { 0, 0, 0, 0 }, pattern, pattern, 1e18, true, a.now, tick, { nullptr, nullptr, 0, -1, false }, &a);
  }
  int n = 0;
  for (int i = 0; i < a.count; ++i) {
    PreviewNote& m = notes[i];
    if (m.length < 0) m.length = span - m.start;
    if (m.start + m.length > 0) notes[n++] = m;
  }
  return n;
}

}  // namespace xxl
