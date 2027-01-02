// The two effects, MOTION and REVERB: who goes where, in which order, and that everything from before there were two is as it was.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <vector>
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "stmlib/utils/random.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-86s %9.3f %9.3f %s\n", what, a, b, ok ? "" : "FAIL"); fails += !ok; }
struct Fx { float type, program; };
static const Fx EMPTY = { FX_ODDCOAST, FX_EMPTY }, VOID_ = { FX_ODDCOAST, FX_VOID }, GONG = { FX_ODDCOAST, FX_GONG }, GRAINS = { FX_GRAINS, 0 }, REWIND = { FX_ODDCOAST, FX_REWIND }, SPRINGS = { FX_SPRINGS, 0 }, TAPE = { FX_WORN, 3 };
struct Rig {
  std::unique_ptr<Engine> e{new Engine}; std::vector<float> out; double big = 0;
  void Set(int p, float v, int part = 0) { e->Set(HostIndex(part, p), v); }
  Rig(Fx a, Fx b) { Set(FX_TYPE, a.type); Set(FX_PROGRAM, a.program); Set(FX2_TYPE, b.type); Set(FX2_PROGRAM, b.program); Set(AMP_FX, 1); Set(SEQ_PLAY, 0); }
  void Key(int n, int v) { const uint8_t m[3] = { uint8_t(v ? 0x90 : 0x80), uint8_t(n), uint8_t(v) }; e->Midi(m, 3); }
  void Play(double s) { for (int i = 0; i < int(s * 4000); ++i) { float l[kBlock], r[kBlock]; e->Render(l, r); for (int k = 0; k < kBlock; ++k) { out.push_back(l[k]); out.push_back(r[k]); } } }
  Rig& Notes(double s = 1.5) { stmlib::Random::Seed(1); Play(.1); Key(48, 100); Key(55, 90); Play(.4); Key(48, 0); Key(55, 0); Play(s); return *this; }
};
static double Level(const std::vector<float>& x, double from = 0, double to = 99) { double s = 1e-20; size_t a = size_t(from * 96000), b = std::min(x.size(), size_t(to * 96000)); for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return 10 * log10(s / (b - a)); }
static double Differ(const std::vector<float>& x, const std::vector<float>& y) { std::vector<float> d(x.size()); for (size_t i = 0; i < x.size(); ++i) d[i] = x[i] - y[i]; return Level(d); }
// The biggest corner in the sound: what a click is.
static double Corner(const std::vector<float>& x, double from, double to) { double m = 0; for (size_t i = size_t(from * 96000) / 2 * 2; i < size_t(to * 96000); i += 2) m = std::max(m, double(fabsf(x[i + 2] - 2 * x[i] + x[i - 2]))); return m; }

int main() {
  // ---- what it is called, and what old songs say ----
  Check("an old song or sound has an EMPTY second effect, and sends to MOTION", FxIsEmpty(MissingOf(0, FX2_TYPE), MissingOf(0, FX2_PROGRAM)) && MissingOf(3, PART_GOES) == 0 && MissingOf(0, FX_ORDER) == 0);
  { bool ok = true; for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); ok &= HostIndex(k, p) == i; } Check("every parameter finds its way to the host and back", ok, kNumHost); }
  { bool ok = true, same = true; for (int i = 0; i < kNumDestinations; ++i) { ok &= OfHost(SLOT1_DST, float(double(ToHost(SLOT1_DST, float(i))) / 199 * 199)) == i; if (i < 200) same &= ToHost(SLOT1_DST, float(i)) == i; }
    Check("a destination finds its way too, and the first 200 are where they were", ok && same && HostMax(SLOT1_DST) == 199, kNumDestinations); }
  { const auto At = [](Fx a, Fx b) { return SlotOfPlace(PLACE_REVERB, a.type, a.program, b.type, b.program); };
    Check("a room is REVERB wherever it stands, and what moves is MOTION", At(GRAINS, EMPTY) == 1 && At(VOID_, EMPTY) == 0 && At(EMPTY, GRAINS) == 0 && At(EMPTY, SPRINGS) == 1 && At(EMPTY, EMPTY) == 1 && At(TAPE, VOID_) == 1 && At(SPRINGS, REWIND) == 0); }
  { bool ok = true; for (int p = FX_DENSITY; p <= FX_SHAPE_RND; ++p) { const int q = ToFx(1, p); const ParamInfo &a = kParams[p], &b = kParams[q]; ok &= ToFx(0, q) == p && a.kind == b.kind && a.min == b.min && a.max == b.max && a.def == b.def && !strcmp(a.label, b.label); } Check("the knobs of both are the same ones", ok && ToFx(1, FX_TYPE) == FX2_TYPE && ToFx(0, FX2_PROGRAM) == FX_PROGRAM); }
  { std::vector<float> h(kNumHost), g(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); h[i] = g[i] = DefaultOf(k, p); } h[HostIndex(0, FX2_PROGRAM)] = FX_DAWN; h[HostIndex(0, FX2_SIZE)] = .25f; h[HostIndex(0, PART_GOES)] = 1; h[HostIndex(0, SLOT3_DST)] = float(kNumDestinations - 1);
    const bool ok = ReadSound(WriteSound(h.data(), 0), 0, g.data()); Check("a SOUND has both effects in it", ok && g[HostIndex(0, FX2_PROGRAM)] == FX_DAWN && g[HostIndex(0, FX2_SIZE)] == .25f && g[HostIndex(0, PART_GOES)] == 1 && g[HostIndex(0, SLOT3_DST)] == kNumDestinations - 1); }

  // ---- the ways ----
  Rig dry(EMPTY, EMPTY); dry.Set(AMP_FX, 0); dry.Notes();
  Check("both EMPTY: a straight wire, as loud as with no FX SEND", Differ(Rig(EMPTY, EMPTY).Notes().out, dry.out) < -110, Differ(Rig(EMPTY, EMPTY).Notes().out, dry.out), Level(dry.out));
  for (Fx f : { VOID_, GRAINS, SPRINGS, TAPE }) {
    Rig a(f, EMPTY), b(EMPTY, f); const bool room = FxIsRoom(f.type, f.program);
    const double one = Differ(a.Notes().out, b.Notes().out); char t[99]; snprintf(t, 99, "%s %.0f: the same in either slot", room ? "REVERB" : "MOTION", f.type); Check(t, f.type == FX_GRAINS ? fabs(Level(a.out) - Level(b.out)) < 1 : one < -90, one, Level(a.out));      // grains fall by chance
    Rig c(f, EMPTY); c.Set(PART_GOES, 1); c.Set(FX_ORDER, 1); const double two = Differ(c.Notes().out, a.out);
    Rig d(f, EMPTY); d.Set(PART_GOES, 1); const double three = Differ(d.Notes().out, room ? a.out : dry.out);
    Rig g(f, EMPTY); g.Set(FX_ORDER, 1); g.Notes(); const double four = Differ(g.out, room ? dry.out : a.out);
    Check("  and with the other one EMPTY the sound goes on to it, or past it", two < (f.type == FX_GRAINS ? 0 : -90) && three < -60 && four < -60, std::max(two, three), four);
  }
  { Rig a(GRAINS, VOID_), b(GRAINS, EMPTY); a.Set(FX_INTO, 0); Check("INTO 0: a part in MOTION is not heard in REVERB", Differ(a.Notes().out, b.Notes().out) < -100, Differ(a.out, b.out)); }
  { Rig a(TAPE, VOID_), b(EMPTY, VOID_), c(TAPE, EMPTY); for (Rig* g : { &a, &b, &c }) { g->Set(FX2_DRYWET, 1); g->Set(FX2_REVERB, .7f); } a.Set(FX_INTO, 1); a.Notes(); b.Notes(); c.Notes();
    Check("INTO 100 %: the tape is heard only through the room, which rings after it", Level(a.out, 1.2, 1.8) > Level(c.out, 1.2, 1.8) + 15 && Differ(a.out, b.out) > Level(a.out) - 12, Level(a.out, 1.2, 1.8), Level(c.out, 1.2, 1.8)); }
  { Rig a(TAPE, GONG), b(TAPE, GONG); for (Rig* g : { &a, &b }) { g->Set(FX_INTO, 1); g->Set(FX2_DRYWET, 1); } b.Set(FX_ORDER, 1); b.Set(PART_GOES, 1); Check("ORDER: the tape into the gong is not the gong into the tape", Differ(a.Notes().out, b.Notes().out) > Level(a.out) - 15, Level(a.out), Level(b.out)); }
  { Rig a(GRAINS, VOID_); a.Set(PART_GOES, 1); Rig b(EMPTY, VOID_); Check("GOES TO REVERB: past MOTION", Differ(a.Notes().out, b.Notes().out) < -100, Differ(a.out, b.out)); }

  // ---- changes while it sounds ----
  { const auto Held = [](std::function<void(Rig&, bool)> turn, double* before, double* during) {
      Rig a(TAPE, VOID_); a.Set(FX_INTO, .7f); a.Set(OSC_A_MODEL, 1); a.Set(OSC_A_TIMBRE, 0); a.Set(OSC_A_MORPH, 0); a.Set(OSC_A_HARMONICS, 0); a.Set(ENV1_TIME3, 1); a.Play(.1); a.Key(40, 100); a.Play(1.5);
      for (int i = 0; i < 10; ++i) { turn(a, i & 1); a.Play(.05); } *before = Corner(a.out, 1, 1.6); *during = Corner(a.out, 1.6, 2.09); };
    double q, z;
    Held([](Rig& a, bool on) { a.Set(FX_ORDER, !on); }, &q, &z); Check("ORDER turned round ten times while a note sounds: no click", z < 3 * q + .002, q, z);
    Held([](Rig& a, bool on) { a.Set(PART_GOES, !on); }, &q, &z); Check("GOES TO, the same", z < 3 * q + .002, q, z);
    Held([](Rig& a, bool on) { a.Set(FX_INTO, !on); }, &q, &z); Check("INTO from 0 to 100 %, the same", z < 3 * q + .002, q, z);
    Held([](Rig& a, bool on) { a.Set(FX2_PROGRAM, on ? float(FX_VOID) : float(FX_EMPTY)); }, &q, &z); Check("REVERB EMPTY and back, the same", z < 3 * q + .004, q, z); }

  // ---- steps and lines ----
  { const auto With = [](int dst, int src) { Rig a(GRAINS, VOID_); a.Set(PART_GOES, 1); if (dst) { a.Set(SLOT1_SRC, float(src)); a.Set(SLOT1_DST, float(dst)); a.Set(SLOT1_AMT, .8f); } a.Notes(); return a.out; };
    const std::vector<float> none = With(0, 0); int first = 0; for (int i = 1; i < kNumDestinations; ++i) if (kDestinations[i].param == FX2_DENSITY) first = i;
    bool ok = first >= 192; for (int i = first; i < kNumDestinations; ++i) { const int p = kDestinations[i].param; if (p == FX_INTO || p == FX2_PITCH || p == FX2_SEED || p == FX2_FREEZE) continue; if (Differ(With(i, SRC_VELOCITY), none) < -90) { printf("%s ", kDestinations[i].name); ok = false; } } Check("a line can move the knobs of the second effect", ok, kNumDestinations - first); }
  { Rig a(GRAINS, VOID_), b(GRAINS, VOID_); for (Rig* g : { &a, &b }) { g->Set(SEQ_PLAY, 1); g->Set(SEQ_CLOCK, 1); g->Set(PART_GOES, 1); PartPattern p; p.length = 4; p.step[0].bits = T_ALL; if (g == &b) { p.Put({ 0, short(FX2_SEED), 1, 0, 0 }); p.Put({ 2, short(FX2_FREEZE), 1, 0, 0 }); } g->e->SetPattern(0, 0, p); }
    int seen = 0; for (int i = 0; i < 40; ++i) { a.Play(.02); b.Play(.02); seen |= b.e->buttons(); } Check("a step presses POKE and FREEZE of the second effect, and not of the first", seen == 12 && a.e->buttons() == 0 && Differ(a.out, b.out) > -80, seen, Differ(a.out, b.out)); }

  // ---- FRAME, with up to four effects at once ----
  { const Fx f[6][4] = { { GRAINS, VOID_, TAPE, SPRINGS }, { GRAINS, EMPTY, GRAINS, VOID_ }, { VOID_, EMPTY, GRAINS, GONG }, { GRAINS, EMPTY, VOID_, EMPTY }, { REWIND, GONG, TAPE, VOID_ }, { TAPE, VOID_, EMPTY, EMPTY } }; double worst = 0, jump = 0, ends = -200;
    for (const Fx* x : f) {
      static std::unique_ptr<Engine::Away> away; away.reset(new Engine::Away); There& t = away->there; t.whole = true; for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); t.v[i] = DefaultOf(k, p); }
      Rig a(x[0], x[1]), b(x[2], x[3]), c(x[0], x[1]); for (Rig* g : { &a, &b, &c }) { g->Set(OSC_A_MODEL, 1); g->Set(OSC_A_TIMBRE, 0); g->Set(ENV1_TIME3, 1); g->Set(OSC_A_DRIFT, 0); g->Set(OSC_B_DRIFT, 0); } for (int i = 0; i < kNumHost; ++i) t.v[i] = b.e->Get(i);
      a.e->SetAway(away.get()); for (Rig* g : { &c, &a }) { stmlib::Random::Seed(1); g->Play(.1); g->Key(45, 100); g->Play(.9); } { const double d = Differ(a.out, c.out); if (x[0].type == FX_GRAINS) { if (fabs(Level(a.out) - Level(c.out)) > 1) ends = 0; } else ends = std::max(ends, d); }
      for (int i = 0; i <= 200; ++i) { a.Set(FRAME, i / 200.0f); a.Play(.01); } a.Play(.3); for (float v : a.out) worst = std::max(worst, double(fabsf(v))); jump = std::max(jump, Corner(a.out, 1, 3.2) - Corner(a.out, .6, 1)); a.e->SetAway(nullptr);
    }
    Check("FRAME at 0 is what it was without", ends < -100, ends); Check("FRAME through two and two effects: nothing blows up and nothing clicks", worst < 1.01 && jump < .06, worst, jump); }
  printf(fails ? "%d WRONG\n" : "all good\n", fails);
  return fails != 0;
}
