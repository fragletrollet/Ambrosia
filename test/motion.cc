// What a modulator can be instead of a wave: S&H, ROAM, PENDULUM, FLURRY, SPRING, MOON.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include "core/engine.h"
#include "core/modulation.h"
#include "core/motion.h"
#include "core/params.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-74s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
typedef std::vector<float> V;
struct Mod {
  float p[MOD2_RATE - MOD1_RATE]; Motion m; int type;
  Mod(int t, uint32_t seed = 1) : type(t) { for (int i = 0; i < MOD2_RATE - MOD1_RATE; ++i) p[i] = kParams[MOD1_RATE + i].def; P(MOD1_CYCLE) = 1; m.Init(seed); }
  float& P(int param) { return p[param - MOD1_RATE]; }
  // every: a note again after so many seconds. from: a slow sine to listen to.
  V Run(double seconds, float hz = 2, double every = 0, bool from = false) {
    V v; const int n = int(seconds * kControlRate), e = int(every * kControlRate);
    for (int i = 0; i < n; ++i) { const float s = sinf(i * .002f); v.push_back(m.Process(type, p, hz, nullptr, true, e && i % e == 0, from ? &s : nullptr)); }
    return v;
  }
};
static float Span(const V& v) { float a = 9, b = -9; for (float x : v) a = std::min(a, x), b = std::max(b, x); return b - a; }
static float Apart(const V& a, const V& b) { float s = 0; for (size_t i = 0; i < a.size(); ++i) s += fabsf(a[i] - b[i]); return s / a.size(); }
static const int kKnobs[5] = { MOD1_RATE, MOD1_SHAPE, MOD1_SLOPE, MOD1_SMOOTH, MOD1_SHIFT };

static V Song(int type, int sync, double start, double blocks) {      // LFO 1 of a whole engine
  std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[LFO1_TYPE] = type; p[LFO1_SYNC] = sync; p[SEQ_CLOCK] = 1;
  float a[kBlock], b[kBlock]; V v; for (int i = 0; i < int(start); ++i) e->Render(a, b);
  for (int round = 0; round < 2; ++round) { p[SEQ_PLAY] = 1; for (int i = 0; i < int(blocks); ++i) { e->Render(a, b); v.push_back(e->lfo(0, 0)); } p[SEQ_PLAY] = 0; for (int i = 0; i < 997; ++i) e->Render(a, b); }
  return v;
}

int main() {
  bool range = true, same = true, voices = true, live = true, knobs = true, notes = true, heard = true, smooth = true;
  for (int t = 1; t < kNumMotions; ++t) {
    { Mod a(t), b(t), c(t, 2); const V x = a.Run(20); same &= x == b.Run(20); voices &= t == MOTION_MOON ? true : Apart(x, c.Run(20)) > .02f; }
    for (int k = 1; k < 4; ++k) {      // nothing is dead: every end of every knob moves, and every knob changes something
      V at[3]; for (int i = 0; i < 3; ++i) { Mod a(t); a.P(kKnobs[k]) = i * .5f; at[i] = a.Run(20); const float s = Span(at[i]); if (s < .3f) { live = false; printf("  %s knob %d at %.1f: %.2f\n", kMotionNames[t], k, i * .5, s); } for (float x : at[i]) range &= std::isfinite(x) && x >= (t == MOTION_FLURRY ? 0 : -1) && x <= 1; }
      if (Apart(at[0], at[1]) < .02f || Apart(at[1], at[2]) < .02f) { knobs = false; printf("  %s knob %d: %.3f %.3f\n", kMotionNames[t], k, Apart(at[0], at[1]), Apart(at[1], at[2])); }
    }
    { Mod a(t); a.P(MOD1_CYCLE) = 0; const V x = a.Run(8, 2, 1); const V one(x.begin() + 8000, x.begin() + 12000), two(x.begin() + 12000, x.begin() + 16000); if (Span(x) < .3f) { notes = false; printf("  %s per note: %.2f\n", kMotionNames[t], Span(x)); } if (t != MOTION_MOON && t != MOTION_PENDULUM) notes &= Apart(one, two) > .01f; }
    if (Listens(t)) { Mod a(t), b(t); const V x = a.Run(20, 2, 0, true); heard &= Span(x) > .5f && Apart(x, b.Run(20)) > .1f; }
    if (t != MOTION_SH && t != MOTION_FLURRY) { Mod a(t); const V x = a.Run(20); for (size_t i = 1; i < x.size(); ++i) smooth &= fabsf(x[i] - x[i - 1]) < .03f; }
  }
  Check("finite and within -1 to 1, FLURRY 0 to 1", range); Check("the same again from the start of a song", same); Check("two voices go their own ways", voices);
  Check("every end of every knob still moves", live); Check("every knob does something", knobs); Check("CYCLE off: once per note, and not the same note twice", notes);
  Check("S&H and SPRING follow what they listen to", heard); Check("no steps, but for S&H and FLURRY", smooth);
  { Mod a(MOTION_SH); a.P(MOD1_SHAPE) = 1; const V x = a.Run(12, 2); bool loop = true; for (int i = 4 * 4000 + 100; i + 16000 < int(x.size()); i += 500) loop &= fabsf(x[i] - x[i + 16000]) < 1e-3f; Check("S&H with REPEATS at the top: a loop of eight", loop); }
  { Mod a(MOTION_MOON); MotionHz(MOTION_MOON, a.p, 120); float lo = MotionHz(MOTION_MOON, [&] { a.P(MOD1_RATE) = 0; return a.p; }(), 120), hi = MotionHz(MOTION_MOON, [&] { a.P(MOD1_RATE) = 1; return a.p; }(), 120); printf("MOON: %.1f s to %.0f min\n", 1 / hi, 1 / lo / 60); Check("MOON takes its time", 1 / lo > 1800 && 1 / hi < 10); }
  for (int sync = 0; sync < 2; ++sync) { bool ok = true; for (int t = 1; t < kNumMotions; ++t) { const V v = Song(t, sync ? 6 : 0, t * 333, 16000); const V a(v.begin() + 50, v.begin() + 16000), b(v.begin() + 16050, v.end()); if (Apart(a, b) > .002f) { ok = false; printf("  %s: %.4f\n", kMotionNames[t], Apart(a, b)); } } Check(sync ? "LFO in time with the song: the same when it is played again" : "LFO, free: the same when the song is played again", ok); }
  srand(1); bool sane = true;
  for (int i = 0; i < 300; ++i) { Mod a(1, i); for (int k = 0; k < 3000; ++k) { if (k % 50 == 0) { a.type = 1 + rand() % (kNumMotions - 1); const int q = kKnobs[1 + rand() % 4]; a.P(q) = rand() % 3 ? rand() / float(RAND_MAX) : rand() % 2; a.P(MOD1_CYCLE) = rand() % 2; } const double place = rand() % 9 * 1e5; const float s = rand() % 3 - 1, x = a.m.Process(a.type, a.p, rand() % 9 ? 2 : 4000, rand() % 2 ? &place : nullptr, rand() % 50, rand() % 40 == 0, rand() % 2 ? &s : nullptr); sane &= std::isfinite(x) && x >= -1 && x <= 1; } }
  Check("any knobs, also while it moves", sane);
  for (int t = 1; t < kNumMotions; ++t) { Mod a(t); const auto t0 = std::chrono::steady_clock::now(); const V x = a.Run(100); printf("%-9s %.0f ns a block\n", kMotionNames[t], std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / x.size() * 1e9); }
  return fails;
}
