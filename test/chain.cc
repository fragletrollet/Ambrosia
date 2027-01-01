// The way of every note through CHANCE, RANDOM, TIMING and DEJA VU, without sound.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <vector>
#include "core/chain.h"
#include "core/params.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-76s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
struct Event { double at; bool on; int id; float pitch, velocity; };
static const double kSpan = 120.0 / 60 * 12 / 48000, kStep = .25;
struct Rig : ChainSink {
  Chain c; ChainKnobs k; std::vector<Event> e; std::map<int, int> down; double now = 0; int stray = 0;
  Rig(uint32_t seed = 1) { c.Init(seed); }
  void ChainOn(int id, float pitch, float velocity, float random, int, bool) override { e.push_back({ now, true, id, pitch, velocity }); down[id] = 1; if (!(random >= -1 && random <= 1)) ++stray; }
  void ChainOff(int id) override { e.push_back({ now, false, id, 0, 0 }); stray += !down[id]; down[id] = 0; }
  void Run(double beats) { for (long i = lround(beats / kSpan); i--;) { c.Process(kSpan, this); now += kSpan; } }
  void Key(int key, float v = .8f) { c.Arrive(k); c.Key(k, key, float(key), v, kStep, 0, 0, this); }
  void Up(int key) { c.Release(Chain::KEYS, key, this); }
  void Step(float pitch, double length = .125) { c.Step(k); c.Note(k, 128 + int(pitch), pitch, .8f, kStep, .5 * kStep * k.timing, length, 0, this); }
  int Down() const { int n = 0; for (auto& i : down) n += i.second; return n; }
  std::vector<Event> Ons() const { std::vector<Event> r; for (auto& i : e) if (i.on) r.push_back(i); return r; }
};
int main() {
  { Rig r; r.Key(61); r.Key(64, .3f); r.Run(.1); r.Up(61); r.Run(.1); r.Up(64); const auto& e = r.e;
    Check("neutral: a key comes out as it was, in the same block", e.size() == 4 && e[0].at == 0 && e[0].pitch == 61 && e[0].id == 61 && e[1].velocity == .3f && !e[2].on && e[2].id == 61 && fabs(e[2].at - .1) < kSpan && e[3].id == 64); }
  { Rig r; for (int i = 0; i < 16; ++i) { r.Step(48 + i); r.Run(kStep); } const auto o = r.Ons(); bool ok = o.size() == 16; for (int i = 0; ok && i < 16; ++i) ok = fabs(o[i].at - i * kStep) < 2 * kSpan * (i + 1) && o[i].pitch == 48 + i; Check("neutral: steps are on time", ok && !r.Down()); }
  { Rig r; r.k.chance = .7f; for (int i = 0; i < 4000; ++i) { r.Key(60); r.Run(.1); r.Up(60); r.Run(.02); } const double part = r.Ons().size() / 4000.0; printf("  CHANCE 70 %%: %.1f %% play\n", 100 * part);
    Check("CHANCE lets the right share through, and no key off without its on", fabs(part - .7) < .03 && !r.stray && !r.Down()); }
  { Rig r; r.k.chance = 0; r.Key(60); r.k.otherwise = B_UP; r.Run(.1); r.Up(60); r.Key(60); r.Run(.1); r.Up(60); r.Run(.1); Check("CHANCE 0: silence, or what OTHERWISE says", r.Ons().size() == 1 && r.Ons()[0].pitch == 72 && !r.Down()); }
  { Rig r; r.k.chance = 0; r.k.otherwise = B_ROLL3; r.Step(50); r.Run(.3); const auto o = r.Ons(); bool even = o.size() == 3; for (size_t i = 0; i < o.size(); ++i) even &= fabs(o[i].at - i * kStep / 3) < 3 * kSpan; Check("a roll of three in the time of one step, then silence", even && !r.Down() && !r.stray);
    r.e.clear(); r.Key(50); r.Run(.3); const size_t n = r.Ons().size(); const bool held = r.Down() == 1; r.Up(50); Check("a played roll holds its last repeat until the key is up", n == 3 && held && !r.Down() && !r.stray); }
  { const std::set<int> minor = { 0, 2, 3, 5, 7, 8, 10 }; bool scale = true, reach = true; std::set<int> far, none; float most = 0;
    for (float amount : { .1f, .25f, 1.0f }) { Rig r; r.k.random = amount; for (int i = 0; i < 3000; ++i) { r.Key(60); r.Run(.1); r.Up(60); } for (auto& o : r.Ons()) { scale &= minor.count(int(lrintf(o.pitch)) % 12) > 0; reach &= fabsf(o.pitch - 60) <= 24 * amount + .01f; most = std::max(most, fabsf(o.pitch - 60)); } }
    printf("  RANDOM: furthest %.0f semitones\n", most); Check("RANDOM stays in the scale and in reach", scale && reach && most > 18);
    Rig r; r.k.random = 1; r.k.notes = 1; for (int i = 0; i < 500; ++i) { r.Key(61); r.Run(.1); r.Up(61); } for (auto& o : r.Ons()) far.insert(int(o.pitch)); bool octaves = true; for (int p : far) octaves &= (p - 61) % 12 == 0; Check("with NOTES at the top only octaves of the note itself", octaves && far.size() == 5);
    Rig q; q.Key(61); Check("RANDOM 0 leaves a note outside the scale alone", q.Ons()[0].pitch == 61); }
  { Rig r; r.k.timing = 1; double worst = 0, sum = 0; bool length = true; for (int i = 0; i < 1000; ++i) { r.e.clear(); const double at = r.now; r.Key(60); r.Key(64); r.Run(.05); r.Up(60); r.Up(64); r.Run(.3);
      const auto o = r.Ons(); if (o.size() != 2 || o[0].at != o[1].at) { length = false; break; } worst = std::max(worst, o[0].at - at); sum += o[0].at - at; length &= fabs(r.e[2].at - o[0].at - .05) < 2 * kSpan; }
    printf("  TIMING on keys: up to %.3f beats late, %.3f on average\n", worst, sum / 1000); Check("TIMING: keys come up to half a step late, chords together, with their length", length && worst <= .125 + 2 * kSpan && worst > .12 && fabs(sum / 1000 - .0625) < .004 && !r.stray); }
  { Rig r; r.k.timing = 1; double early = 0, late = 0; for (int i = 0; i < 2000; ++i) { const double at = r.now + .125; r.e.clear(); r.Step(60, .05); r.Run(.25 + .1); const double d = r.Ons().size() == 1 ? r.Ons()[0].at - at : 9; early = std::min(early, d); late = std::max(late, d); }
    printf("  TIMING on steps: %.3f to %+.3f beats\n", early, late); Check("TIMING: steps come up to half a step early or late", early < -.12 && early > -.13 && late > .12 && late < .13 && !r.Down()); }
  { auto Line = [](float again, int count, uint32_t seed) { Rig r(seed); r.k.random = 1; r.k.chance = .8f; r.k.timing = .5f; r.k.deja_vu = again; r.k.loop = 5; std::vector<float> v; for (int i = 0; i < count; ++i) { r.e.clear(); const double at = r.now; r.Step(60, .05); r.Run(.4); const auto o = r.Ons(); v.push_back(o.empty() ? -1 : float(o[0].pitch * 1000 + lround((o[0].at - at) * 1000))); } return v; };
    const auto v = Line(.5f, 60, 3), w = Line(0, 60, 3), x = Line(1, 400, 3); bool same = true; int again = 0; for (int i = 10; i < 60; ++i) { same &= fabsf(v[i] - v[i - 5]) < 2; again += fabsf(w[i] - w[i - 5]) < 2; }
    std::set<int> kinds; for (int i = 20; i < 400; ++i) kinds.insert(int(x[i] / 20)); printf("  DEJA VU 0: %d of 50 as five before. At the top: %zu different ones\n", again, kinds.size());
    Check("DEJA VU in the middle repeats chance, pitch and timing together", same); Check("DEJA VU 0 is new every time, at the top the old ones come in any order", again < 15 && kinds.size() >= 3 && kinds.size() <= 5); }
  { Rig r; r.k.random = 1; r.k.notes = 1; bool ok = true; int met = 0; for (int i = 0; i < 3000; ++i) { r.e.clear(); r.Key(48); r.Key(60); r.Key(72); r.Run(.05); const int on = int(r.Ons().size()); met += on < 3; std::set<int> p; for (auto& o : r.Ons()) ok &= p.insert(int(o.pitch)).second; r.Up(60); r.Run(.01); r.Up(48); r.Up(72); ok &= r.Down() == 0; r.Run(.05); }
    printf("  three keys met on one pitch in %d of 3000 chords\n", met); Check("two keys on the same pitch sound once, until both are up", ok && met > 100 && !r.stray); }
  { Rig r; r.Step(50, -1); r.Run(.25); r.Step(50, -1); r.Run(.25); r.Step(55, .1); const auto o = r.Ons(); const bool legato = r.e.size() == 3 && r.e[1].on && !r.e[2].on; r.Run(.25); Check("ties: the same note goes on, another one overlaps", o.size() == 2 && legato && !r.Down());
    r.Step(50, -1); r.Run(.25); r.c.Untie(0, &r); Check("a rest ends a tie", !r.Down() && !r.stray); }
  // Everything at once, for a long time: whatever starts also stops.
  for (int seed = 1; seed <= 4; ++seed) { Rig r(seed); srand(seed); std::set<int> held; double next = 0; long ons = 0; bool fine = true;
    for (int i = 0; i < 400000; ++i) {
      if (rand() % 2000 == 0) { r.k.chance = rand() % 5 / 4.0f; r.k.random = rand() % 4 / 3.0f; r.k.timing = rand() % 3 / 2.0f; r.k.deja_vu = rand() % 5 / 4.0f; r.k.otherwise = rand() % kNumBranches; r.k.notes = rand() % 3 / 2.0f; r.k.velocity = r.k.length = rand() % 2; r.k.loop = 1 + rand() % 16; }
      if (rand() % 30 == 0) { const int key = 40 + rand() % 30; if (held.count(key) && rand() % 4) { held.erase(key); r.Up(key); } else { held.insert(key); r.Key(key); } }
      if (r.now >= next) { next += kStep; r.c.Step(r.k); const int n = rand() % 5; if (!n) r.c.Untie(0, &r); for (int j = 0; j < n; ++j) r.c.Note(r.k, 128 + 40 + j * 4, float(40 + j * 4), .7f, kStep, .125 * r.k.timing, rand() % 3 ? .1 : -1, 0, &r); }
      r.Run(4 * kSpan); ons += r.e.size(); for (auto& o : r.Ons()) fine &= o.pitch >= 0 && o.pitch <= 127 && o.velocity > 0 && o.velocity <= 1; r.e.clear();
    }
    for (int key : held) r.Up(key); r.c.Untie(0, &r); r.Run(4); printf("  seed %d: %ld events, %d left down, %d stray, %d dropped\n", seed, ons, r.Down(), r.stray, r.c.dropped()); Check("a long wild run leaves nothing hanging", fine && !r.Down() && !r.stray && !r.c.dropped()); }
  printf("%d failures\n", fails);
  return fails;
}
