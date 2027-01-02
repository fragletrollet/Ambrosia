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
  { // lines that open and close other lines. The far band of the voice EQ shows what arrives.
    auto F = [](Rig& g) { int v = 0; while (v < 15 && !g.e.voice_[v].active()) ++v; return g.e.voice_[v].eq_[1].f; };
    auto Start = [](Rig& g) { g.Set(VEQ_LOMID, .5f); g.Set(VEQ_LOMID_F, .2f); g.Set(ENV1_TIME3, 1); g.Wheel(127); };
    Rig g; Start(g); g.Slot(4, SRC_WHEEL, "VOICE LO MID HZ", 0); g.Slot(2, SRC_VELOCITY, "LINE 5 DEPTH", .5f); g.Note(50, 127); g.Run(.3);
    const float half = F(g); g.Slot(2, SRC_VELOCITY, "LINE 5 DEPTH", 0); g.Run(.3); const float shut = F(g); g.Slot(4, SRC_WHEEL, "VOICE LO MID HZ", .3f); g.Slot(2, SRC_VELOCITY, "LINE 5 DEPTH", -.4f); g.Run(.3); const float turned = F(g);
    printf("  a line opens another: band at %.3f, shut %.3f, upside down %.3f\n", half, shut, turned);
    Check("a line moves the depth of another: open, shut and upside down", fabsf(half - .7f) < .01f && fabsf(shut - .2f) < .01f && fabsf(turned - .1f) < .01f && g.e.Get(HostIndex(0, SlotParam(4) + 2)) == .3f);
    Rig h; Start(h); h.Slot(0, SRC_WHEEL, "VOICE LO MID HZ", 0); h.Slot(7, SRC_WHEEL, "LINE 1 DEPTH", 0); h.Slot(3, SRC_WHEEL, "LINE 8 DEPTH", .5f); h.Slot(1, SRC_WHEEL, "LINE 8 DEPTH", -.1f); h.Note(50, 127); h.Run(.0005); const float at_once = F(h); h.Run(.3); const float chain = F(h);
    h.Wheel(0); h.Run(.3); const float none = F(h); h.Wheel(127); h.Slot(3, SRC_WHEEL, "LINE 8 DEPTH", 1); h.Slot(1, SRC_WHEEL, "LINE 8 DEPTH", 1); h.Slot(0, SRC_WHEEL, "VOICE LO MID HZ", .5f); h.Run(.3); const float top = F(h);
    printf("  a chain of three: %.3f, in the first block %.3f, wheel down %.3f, all the way %.3f\n", chain, at_once, none, top);
    Check("a chain works from its far end, and stops at 100 %", fabsf(chain - .6f) < .01f && fabsf(at_once - .6f) < .01f && fabsf(none - .2f) < .01f && fabsf(top - 1) < .01f);
    Rig r; Start(r); r.Slot(0, SRC_WHEEL, "VOICE LO MID HZ", .2f); r.Slot(1, SRC_WHEEL, "LINE 3 DEPTH", 1); r.Slot(2, SRC_WHEEL, "LINE 2 DEPTH", 1); r.Slot(3, SRC_WHEEL, "LINE 4 DEPTH", 1); r.Slot(4, SRC_WHEEL, "LINE 20 DEPTH", 1); r.Note(50, 127); r.Run(.3);
    const MatrixPlan& m = r.e.part_[0].shared.matrix; Check("loops, and a line that opens nothing, are left out", fabsf(F(r) - .4f) < .01f && m.rows == 1 && !m.deep && !m.deep_shared);
    Rig s; s.Set(SEQ_CLOCK, 1); s.Set(SEQ_PLAY, 1); s.Slot(0, SRC_WHEEL, "SEQ TRANSPOSE", 0); s.Slot(1, SRC_WHEEL, "LINE 1 DEPTH", .5f); s.Slot(2, SRC_WHEEL, "FX A REVERB", 0); s.Slot(3, SRC_WHEEL, "LINE 3 DEPTH", .25f); s.Set(FX_REVERB, .1f); s.Wheel(127); s.On(1); s.Run(.1);
    float saved[NUM_PARAMS]; s.e.MoveShared(saved); const float reverb = s.e.part_[0].params[FX_REVERB]; std::copy(saved, saved + EQ_ON - FX_DENSITY, s.e.part_[0].params + FX_DENSITY);
    const float note = s.e.voice_[s.e.part_[0].first + s.e.part_[0].last].note(); printf("  the sequencer %.0f notes up, REVERB at %.2f\n", note - 48, reverb);
    Check("the same for lines that move the sequencer and the effects", fabsf(note - 60) < .5f && fabsf(reverb - .35f) < .01f);
    Rig o; Start(o); o.Set(SEQ_CLOCK, 1); o.Set(SEQ_PLAY, 1); o.On(1); o.P().step[0].length = 1; o.Slot(0, SRC_WHEEL, "VOICE LO MID HZ", 0); o.Slot(1, SRC_WHEEL, "LINE 1 DEPTH", 0); o.Lock(1, SLOT2_AMT, .75f); o.Run(.1);
    Check("a step sets the depth of a line that opens another", fabsf(F(o) - .7f) < .02f && o.e.part_[0].shared.matrix.row[1].depth == 0); }
  { // the attenuverters of the panel: velocity closes that of the envelope at the cutoff, and so on
    Rig g; g.Note(50, 127); bool all = true;
    for (const char* to : { "A TIMBRE DEPTH", "A MORPH DEPTH", "B TIMBRE DEPTH", "B MORPH DEPTH", "A VCA CV", "B VCA CV", "RM VCA CV", "POST VCA CV", "FILTER MOD", "AMP ENV", "AMP MOD", "PAN MOD" }) all &= Dest(to) && !IsShared(kDestinations[Dest(to)].param) && kDestinations[Dest(to)].param < kNumOld;
    Rig a; a.Set(AMP_LEVEL, 0); a.Set(AMP_ENV, 0); a.Set(AMP_FX, 0); a.Set(ENV1_TIME3, 1); a.Note(50, 127); a.Run(.2); const double quiet = a.Run(.2); a.Slot(0, SRC_WHEEL, "AMP ENV", 1); a.Wheel(127); a.Run(.1); const double loud = a.Run(.2); a.Wheel(0); a.Run(.3); const double again = a.Run(.2);
    printf("  the wheel opens ENV in AMP: %.4f, %.4f, and shut again %.4f\n", quiet, loud, again); Check("the attenuverters of the panel can be moved", all && loud > 20 * quiet + .001 && again < .05 * loud); }
  { // 16 or 32 voices
    auto Keys = [](Rig& g, int n, int velocity) { for (int i = 0; i < n; ++i) g.Note(30 + i, velocity); g.Run(.02); };
    auto Count = [](Rig& g) { int n = 0; for (int v = 0; v < g.e.voices_; ++v) n += g.e.voice_[v].active() && g.e.voice_[v].gate(); return n; };
    Rig g, h; for (Rig* r : { &g, &h }) { r->Set(ENV1_TIME3, 1); r->Set(ENV1_TIME4, 0); } h.Set(VOICE_TOTAL, 1);
    Keys(g, 40, 100); Keys(h, 40, 100); const int a = Count(g), b = Count(h), lights = __builtin_popcount(h.e.SoundingMask()); h.Set(VOICE_TOTAL, 0); h.Run(.02); const int c = Count(h); h.Set(VOICE_TOTAL, 1); h.Run(.02); const int d = Count(h);
    Keys(h, 40, 0); h.Run(.3); const int left = Count(h) + __builtin_popcount(h.e.SoundingMask());
    printf("  40 keys: %d voices, or %d; back to 16: %d, and 32 again: %d; let go: %d\n", a, b, c, d, left); Check("32 voices sound, and none is left over", a == 16 && b == 32 && lights == 16 && c == 16 && d == 16 && !left);
    Rig p; p.Set(VOICE_TOTAL, 1); p.Set(VOICE_COUNT, 4); p.Set(VOICE_COUNT, 3, 1); p.Set(VOICE_MODE, 1, 1); p.Set(PART_CHANNEL, 2, 1); p.Set(ENV1_TIME3, 1); Keys(p, 20, 100); { const uint8_t m[3] = { 0x91, 40, 100 }; p.e.Midi(m, 3); } p.Run(.02);
    bool own = true; for (int v = 0; v < 32; ++v) if (p.e.voice_[v].active()) own &= v % 16 < 4 ? p.e.owner_[v] == 0 : v >= 4 && v < 7 && p.e.owner_[v] == 1;
    printf("  4 voices and a stack of 3, twice as many: %d and %d\n", p.e.part_[0].count, p.e.part_[1].count); Check("a part gets twice its own voices, a stack stays", own && p.e.part_[0].count == 8 && p.e.part_[1].count == 3 && Count(p) == 11);
    { Rig m; m.Set(ENV1_TIME3, 1); m.Set(VOICE_TOTAL, .5f); Keys(m, 40, 100); const int n = Count(m), sounding = m.e.Sounding(); m.Set(VOICE_COUNT, 5); m.Set(VOICE_COUNT, 3, 1); m.Set(VOICE_COUNT, 7, 2); m.Set(VOICE_COUNT, 1, 3); m.Run(.01);
      int sum = 0, place = 0; for (int i = 0; i < 4; ++i) { const auto& r = m.e.part_[i]; sum += r.count; for (int j = 0; j < r.count; ++j) { const int v = Engine::VoiceAt(r, j); place |= (v < 0 || v >= 32 || v % 16 < r.first || v % 16 >= r.first + r.single); } }
      char a[32], b[32], c[32]; FormatParam(VOICE_TOTAL, 0, a, 32); FormatParam(VOICE_TOTAL, .5f, b, 32); FormatParam(VOICE_TOTAL, 1, c, 32);
      printf("  24: %d sound, four parts of 16 together have %d; the choices are %s %s %s\n", n, sum, a, b, c); Check("24 voices, and 0.27's 16 and 32 stay what they were", n == 24 && sounding == 24 && sum == 24 && !place && !strcmp(a, "16") && !strcmp(b, "24") && !strcmp(c, "32")); }
    Rig q, w; w.Set(VOICE_TOTAL, 1); float most = 0; for (int i = 0; i < 9; ++i) { q.Note(40 + 3 * i, 100); w.Note(40 + 3 * i, 100); }
    for (int i = 0; i < 2000; ++i) { q.e.Render(q.l, q.r); w.e.Render(w.l, w.r); for (int k = 0; k < kBlock; ++k) most = std::max(most, fabsf(q.l[k] - w.l[k])); }
    printf("  nine notes with 16 and with 32: biggest difference %.2g\n", most); }
  // LEVEL of an envelope, a modulator or an LFO: half of it is the same as half of every depth it has. And it can be moved and locked.
  for (int i = 0; i < 9; ++i) {
    const int src = i < 5 ? SRC_ENV1 + i : SRC_LFO1 + i - 5, level = ENV1_LEVEL + i; double x[5];
    for (int way = 0; way < 5; ++way) { Rig g; g.Set(AMP_ENV, 0); g.Set(AMP_LEVEL, 1); g.Set(FILTER_FREQ, .5f); g.Set(FILTER_ENV, 0); g.Set(OSC_A_MODEL, 8); g.Set(ENV1_TIME1, .6f); g.Set(ENV2_TIME1, .6f); g.Set(ENV3_TIME1, .6f); g.Set(OSC_A_TIMBRE_MOD, 0);
      g.Set(SLOT1_SRC, src); g.Set(SLOT1_DST, 3); g.Set(SLOT1_AMT, way == 1 ? .5f : 1); if (way == 2) g.Set(level, .5f); if (way == 3) { g.Set(level, 1); g.Slot(1, SRC_WHEEL, kDestinations[183 + i].name, -.5f); g.Wheel(127); } if (way == 4) g.Set(level, 0);
      g.Note(60, 100); g.Run(.25); const Voice* v = NULL; for (int k = 0; k < 16; ++k) if (g.e.voice_[k].active()) v = &g.e.voice_[k]; x[way] = src >= SRC_LFO1 ? g.e.part_[0].sequencer.lfos()[i - 5] : v ? v->source_[src] : 9; }
    printf("  %s %.3f, half %.3f, by the wheel %.3f, none %.3f\n", kParams[level].name, x[0], x[2], x[3], x[4]);
    Check("LEVEL", fabs(x[0]) > .01 && x[1] == x[0] && fabs(x[2] - .5 * x[0]) < 1e-5 && fabs(x[3] - .5 * x[0]) < 1e-3 && x[4] == 0 && IsLockable(level) && IsPartParam(level) && !strncmp(kDestinations[183 + i].name, src >= SRC_LFO1 ? "LFO" : i < 3 ? "ENV" : "MOD", 3));
  }
  { Rig g; g.P().length = 2; g.On(1); g.On(2); g.Lock(2, LFO1_LEVEL, 0); g.Set(SEQ_PLAY, 1); g.Set(LFO1_RATE, .7f); float with = 0, without = 0; for (int i = 0; i < 4000; ++i) { g.e.Render(g.l, g.r); const float x = fabsf(g.e.part_[0].sequencer.lfos()[0]); if (g.e.position(0) % 2 == 1) with = std::max(with, x); else without = std::max(without, x); } printf("  a step without LFO 1: %.3f and %.3f\n", with, without); Check("LEVEL of an LFO in one step", std::min(with, without) < .001f && std::max(with, without) > .1f); }
  printf("%d failures\n", fails); return fails != 0;
}
