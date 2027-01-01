// The matrix on the sequencer, the effects and the master EQ, in the whole engine.
#include <cmath>
#include <cstdio>
#include <set>
#include <cstring>
#include <vector>
#define private public
#include "core/engine.h"
#undef private
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-70s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static int Dest(const char* name) { for (int i = 0; i < kNumDestinations; ++i) if (!strcmp(kDestinations[i].name, name)) return i; printf("no %s\n", name); ++fails; return 0; }
struct Rig {
  Engine e;
  float l[kBlock], r[kBlock];
  void Set(int p, float v, int part = 0) { e.Set(HostIndex(part, p), v); }
  void Slot(int n, int source, const char* to, float depth, int part = 0) { const int s = SlotParam(n); Set(s, source, part); Set(s + 1, Dest(to), part); Set(s + 2, depth, part); }
  double Run(double seconds) { double sum = 0; const int n = int(seconds * 4000); for (int i = 0; i < n; ++i) { e.Render(l, r); for (float x : l) { sum += x * x; if (!std::isfinite(x)) { ++fails; puts("not finite"); return 0; } } } return sqrt(sum / (n * kBlock)); }
  PartPattern& P() { return e.pattern(0, 0); }
  void On(int step) { P().step[step - 1].bits = T_ALL; }
  void Lock(int step, int to, float value, float random = 0, int when = 0) { P().Put({ short(step - 1), short(to), value, random, (unsigned char)when }); }
  void Note(int key, int velocity) { const uint8_t m[3] = { 0x90, uint8_t(key), uint8_t(velocity) }; e.Midi(m, 3); }
  void Wheel(int v) { const uint8_t m[3] = { 0xb0, 1, uint8_t(v) }; e.Midi(m, 3); }
};
int main() {
  for (int i = 1; i < kNumDestinations; ++i) { const int p = kDestinations[i].param; for (int k = 1; k < i; ++k) if (kDestinations[k].param == p) { ++fails; printf("%s twice\n", kDestinations[i].name); } }
  printf("%d destinations, %d sources\n", kNumDestinations - 1, NUM_SLOT_SOURCES - 1);
  { Rig g; g.Wheel(127); g.Set(FX_FREEZE, 0);
    for (int i = 0; i < kNumSlots; ++i) g.Set(SlotParam(i), SRC_WHEEL);
    std::vector<float> before(kNumHost); bool kept = true, moved = true;
    for (int at = 1; at < kNumDestinations; at += 16) {
      for (int i = 0; i < kNumSlots; ++i) { g.Set(SlotParam(i) + 1, std::min(kNumDestinations - 1, at + i)); g.Set(SlotParam(i) + 2, .3f); }
      for (int i = 0; i < kNumHost; ++i) before[i] = g.e.Get(i);
      g.Note(60, 100); g.Run(.05);
      for (int i = 0; i < kNumHost; ++i) kept &= before[i] == g.e.Get(i);
    }
    Check("no destination changes the knob itself", kept && moved); }
  { Rig g; g.Set(FILTER_FREQ, .2f); g.Wheel(127); g.Slot(15, SRC_WHEEL, "FILTER FREQUENCY", .1f); g.Slot(16, SRC_WHEEL, "FILTER FREQUENCY", .2f); g.Slot(31, SRC_WHEEL, "FILTER RESO", .5f); g.Set(FILTER_RESO, 0); g.Slot(31, SRC_WHEEL, "FILTER FREQUENCY", .3f, 1); g.Note(60, 100); g.Run(.3);
    int v = 0; while (!g.e.voice_[v].active()) ++v;
    const MatrixPlan& m = g.e.part_[0].shared.matrix; printf("  slots 16, 17 and 32: %d rows, %d knobs, mask %08x\n", m.rows, m.knobs, m.used); const bool three = m.rows == 3 && m.knobs == 2 && m.used == 0x80018000u && fabsf(g.e.voice_[v].depth_[31] - .5f) < .01f;
    g.Slot(31, SRC_OFF, "FILTER RESO", .5f); g.Run(.05); Check("slots up to 32 work, and an empty one costs nothing", three && m.rows == 2 && g.e.voice_[v].depth_[31] == 0); }
  { Rig g; g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.On(1); g.On(5); g.P().step[4].cv[0] = .5f; g.Slot(3, SRC_STEP_CV1, "SEQ TRANSPOSE", 1);
    g.Run(.02); const float a = g.e.voice_[g.e.part_[0].first + g.e.part_[0].last].note(); g.Run(.52); const float b = g.e.voice_[g.e.part_[0].first + g.e.part_[0].last].note();
    printf("  step 1 plays %.0f, step 5 with CV 1 at half %.0f\n", a, b); Check("a step's own CV moves that step", fabsf(a - 48) < .5f && fabsf(b - 60) < .5f); }
  { Rig g; g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.Set(AMP_FX, 1); g.Set(FX_DRYWET, 1); g.Set(FX_REVERB, 0); g.Set(FX_FEEDBACK, 0); g.Set(ENV1_TIME4, .2f); g.Note(60, 100);
    const double all = (g.Run(1), g.Run(1)); g.Lock(1, FX_SEED, 1); g.On(1); g.P().step[0].length = .9f; const double some = (g.Run(2), g.Run(2)); g.Set(SEQ_PLAY, 0); const double after = (g.Run(1), g.Run(2));
    printf("  grains: by themselves %.3f, one step of sixteen presses SEED %.3f, stopped %.3f\n", all, some, after); Check("steps play the grains, and give them back when they stop", some < .6 * all && some > .02 * all && after > .6 * all); }
  { Rig g; g.Note(60, 127); g.Slot(0, SRC_VELOCITY, "MASTER EQ LOW", -1); g.Slot(1, SRC_VELOCITY, "MASTER EQ LO MID", -1); g.Slot(2, SRC_VELOCITY, "MASTER EQ HI MID", -1); g.Slot(3, SRC_VELOCITY, "MASTER EQ HIGH", -1);
    Rig h; h.Note(60, 127); g.Run(.3); h.Run(.3); const double a = g.Run(.3), b = h.Run(.3); printf("  master EQ turned down by velocity: %.3f against %.3f\n", a, b); Check("the newest voice moves the master EQ", a < .6 * b); }
  { Rig g; g.Set(CHAIN_CHANCE, 0); g.Set(CHAIN_ELSE, B_ROLL3); g.Set(ENV1_TIME1, 0); g.Set(ENV1_TIME4, 0); g.Note(60, 127); int starts = 0; uint32_t last = g.e.clock_; for (int i = 0; i < 2000; ++i) { g.Run(.00026); starts += g.e.clock_ != last; last = g.e.clock_; }
    g.Note(60, 0); g.Run(.3); printf("  a played roll: %d repeats, %d voices left\n", starts, __builtin_popcount(g.e.SoundingMask())); Check("played notes can roll, and stop", starts == 2 && g.e.SoundingMask() == 0); }
  { Rig g; auto Lock = [&](int step, int p, float value, float random, int when = 0) { g.Lock(step, p, value, random, when); };
    auto Cutoff = [&](int v) { return g.e.voice_[v].smooth_[FILTER_FREQ]; };
    g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.Set(FILTER_FREQ, .5f); g.Set(ENV1_TIME4, .7f); for (int s : { 0, 4, 8 }) g.On(1 + s);
    Lock(5, FILTER_FREQ, .9f, 0); Lock(5, OSC_A_MODEL, 11 / 23.0f, 0); Lock(9, FX_REVERB, 1, 0); Lock(9, FILTER_FREQ, -1, .5f); 
    g.P().step[4].note = 5; g.P().step[8].note = 7; g.Note(72, 100); for (int e = 0; e < 3; ++e) g.Set(ENV1_TIME4 + e * kEnvStride, .8f); g.Run(.3); const int keys = 0; const float a = Cutoff(keys), first = Cutoff(1); g.Run(.3); const float b = Cutoff(keys), old = Cutoff(1), c = Cutoff(2), model = g.e.voice_[2].smooth_[OSC_A_MODEL];
    g.Run(.2); const float back = Cutoff(keys), kept = Cutoff(2), home = g.e.Get(FILTER_FREQ);
    printf("  cutoff: played note %.2f, in step 5 %.2f, after it %.2f; notes of steps 1 and 5 %.2f %.2f then %.2f %.2f, model %.0f\n", a, b, back, first, c, old, kept, model);
    Check("a step's own values: its note keeps them, played notes follow", fabsf(a - .5f) < .01f && fabsf(first - .5f) < .01f && fabsf(b - .9f) < .05f && fabsf(back - .5f) < .05f && fabsf(old - .5f) < .01f && fabsf(c - .9f) < .01f && fabsf(kept - .9f) < .01f && model == 11 && home == .5f);
    g.Run(.3); const float r = Cutoff(3); printf("  step 9, half random: %.3f\n", r); Check("a random value round the knob", r != .5f && r > 0 && r < 1);
    g.Set(CHAIN_CHANCE, 0); g.Set(CHAIN_ELSE, B_UP); Lock(5, FILTER_FREQ, .1f, 0, W_ELSE); g.Run(1.5); float low = 1; for (int v = 0; v < 16; ++v) if (g.e.key_[v] >= 256 && g.e.voice_[v].active()) low = std::min(low, Cutoff(v)); printf("  step 5 with its branch: %.2f\n", low); Check("a branch picks the other value", fabsf(low - .1f) < .02f); }
  { Rig g; g.Set(VEQ_LOMID, .5f); g.Set(VEQ_LOMID_F, .2f); g.Wheel(127); g.Slot(0, SRC_WHEEL, "VOICE LO MID HZ", .5f); g.Set(EQ_HIMID, .5f); g.Slot(1, SRC_WHEEL, "MASTER HI MID HZ", .2f); g.Note(50, 100); g.Run(.3); int v = 0; while (!g.e.voice_[v].active()) ++v;
    printf("  voice EQ band: %.3f\n", g.e.voice_[v].eq_[1].f); Check("the matrix moves the frequency of an EQ band", fabsf(g.e.voice_[v].eq_[1].f - .7f) < .01f && g.e.Get(HostIndex(0, VEQ_LOMID_F)) == .2f); }
  { int bad = 0;      // every knob that says it can be locked gets its value, and has its own back afterwards
    for (int q = 0; q < NUM_PARAMS; ++q) {
      if (!IsLockable(q)) continue;
      Rig g; g.Lock(1, q, 1);
      const float knob = g.e.Get(HostIndex(0, q)); static_cast<Conductor&>(g.e).SeqPrepare(0, g.P(), 0, 0); static_cast<Conductor&>(g.e).SeqPrepared(0); static_cast<Conductor&>(g.e).SeqEnter(0, 0, 0, 0);
      const auto& l = g.e.part_[0].live;
      if (l.count != 1 || l.at[0].param != q || l.at[0].value != LockedValue(q, 1)) { ++bad; printf("  no lock: %s\n", kParams[q].symbol); }
      g.e.Restore(0); if (g.e.Get(HostIndex(0, q)) != knob) { ++bad; printf("  not put back: %s\n", kParams[q].symbol); }
    }
    Check("every lockable knob can be locked", !bad); }
  { Rig g; g.Set(VEQ_LOMID, .5f); g.Set(VEQ_LOMID_F, .2f); g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.On(1); g.P().step[0].length = 1; g.Lock(1, VEQ_LOMID_F, .8f); g.Run(.1);
    int v = 0; while (v < 15 && !g.e.voice_[v].active()) ++v; printf("  voice EQ band of the step: %.3f\n", g.e.voice_[v].eq_[1].f); Check("a lock moves a band of the voice EQ", fabsf(g.e.voice_[v].eq_[1].f - .8f) < .02f); }
  { auto Count = [](Rig& g, double seconds) { int n = 0; uint32_t last = g.e.clock_; for (int i = 0; i < seconds * 4000; ++i) { g.Run(.00026); n += g.e.clock_ - last; last = g.e.clock_; } return n; };
    Rig g; g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.Set(ENV1_TIME4, 0); for (int s = 0; s < 16; s += 4) g.On(1 + s);
    const int all = Count(g, 3.95); g.Lock(5, CHAIN_CHANCE, 0); const int some = Count(g, 4);
    printf("  steps: %d notes, with CHANCE locked to 0 on one of four %d\n", all, some); Check("a step can lock CHANCE for itself", all == 8 && some == 6);
    g.Set(CHAIN_CHANCE, 0); g.P().num_locks = 0; const int none = Count(g, 2); const uint32_t c0 = g.e.clock_; g.Note(60, 100); g.Run(.05); const int key = g.e.clock_ - c0; g.Set(CHAIN_FOR, 0); g.Note(62, 100); g.Run(.05); const int free = g.e.clock_ - c0; g.Set(CHAIN_FOR, 1); const int seq = Count(g, 2);
    printf("  CHANCE 0: %d steps, %d keys; for SEQ only %d key; for MIDI only %d steps\n", none, key, free, seq); Check("FOR: the sequencer, the keys, or both", none == 0 && key == 0 && free == 1 && seq == 4);
    g.Set(SEQ_PLAY, 0); g.Set(CHAIN_FOR, 2); g.Set(CHAIN_CHANCE, 1); g.Wheel(127); g.Slot(0, SRC_WHEEL, "NOTE RANDOM", 1); g.Run(.01); std::set<int> pitch; for (int i = 0; i < 20; ++i) { g.Note(48, 100); g.Run(.01); pitch.insert(int(g.e.part_[0].last_note)); g.Note(48, 0); g.Run(.02); }
    printf("  the wheel opens RANDOM: %zu pitches from one key\n", pitch.size()); Check("the matrix moves RANDOM for played notes too", pitch.size() > 5);
    g.Set(SEQ_PLAY, 1); g.Set(CHAIN_TIMING, 1); for (int i = 0; i < 200; ++i) { g.Note(40 + i % 17, i % 3 ? 100 : 0); g.Run(.01); } for (int i = 0; i < 17; ++i) g.Note(40 + i, 0); g.Note(60, 0); g.Note(62, 0); g.Set(SEQ_PLAY, 0); g.Run(3);
    bool gates = false; for (int v = 0; v < 16; ++v) gates |= g.e.voice_[v].gate(); Check("nothing hangs after all of that", !gates); }
  printf("%d failures\n", fails); return fails != 0;
}
