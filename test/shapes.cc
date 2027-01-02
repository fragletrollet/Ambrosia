// SHAPES, the fourth type of envelope. shapes FILE writes the eight curves, 2000 values each, for a picture.
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#include "core/curves.h"
#include "core/engine.h"
#include "core/modulation.h"
#include "core/pattern.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-64s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
struct Env {
  float p[kEnvStride]; Envelope e;
  Env(int shape, float time, float hold, uint32_t seed = 1) { for (int i = 0; i < kEnvStride; ++i) p[i] = kParams[ENV1_TYPE + i].def; p[0] = ENV_SHAPES; Time(time); S(2) = (shape + .5f) / kNumShapes; S(3) = S(4) = .5f; S(5) = 0; S(6) = hold; e.Init(seed); }
  float& S(int slider) { return p[1 + 3 * (slider - 1)]; }
  void Time(float seconds) { S(1) = log2f(seconds * 10) / 8; }
  std::vector<float> Run(double on, double total, double again = 1e9) {
    std::vector<float> v; const int n = int(total * kControlRate), off = int(on * kControlRate), second = int(std::min(again, 1e5) * kControlRate);
    for (int i = 0; i < n; ++i) v.push_back(e.Process(p, i == 0 || i == second, i < off, i == off, 8, 1));
    return v;
  }
};
// At .2 s a hit is so short that the edge of 1 ms takes some of its top.
static float Top(const std::vector<float>& v, double from, double to) { float m = 0; for (size_t i = size_t(from * kControlRate); i < v.size() && i < to * kControlRate; ++i) m = std::max(m, v[i]); return m; }
int main(int c, char** v) {
  if (c > 1) { FILE* f = fopen(v[1], "w"); for (int s = 0; s < kNumShapes; ++s) { Env e(s, .5f, .5f); for (float x : e.Run(.1, .5)) fprintf(f, "%.4f ", x); fprintf(f, "\n"); } fclose(f); return 0; }
  bool range = true, full = true, ends = true, edge = true, gated = true, lets_go = true, loops = true, stops = true, same = true, vary = true, little = true;
  for (int s = 0; s < kNumShapes; ++s) {
    { Env e(s, .5f, .5f); const auto x = e.Run(.01, .6); full &= Top(x, 0, .5) > .9f; ends &= Top(x, .503, .6) == 0; for (size_t i = 1; i < x.size(); ++i) { range &= x[i] >= 0 && x[i] <= 1; edge &= fabsf(x[i] - x[i - 1]) < .251f; } Env g(s, .5f, .5f); same &= g.Run(.01, .6) == x; }
    { Env e(s, .5f, 0); const auto x = e.Run(3, 4); gated &= s == SHAPE_SLAP ? Top(x, 1, 2.9) == 0 && Top(x, 3, 3.1) > .9f : Top(x, 2, 2.9) > .2f; lets_go &= Top(x, 3.51, 4) == 0; }
    { Env e(s, .2f, 1); const auto x = e.Run(1.05, 2); loops &= Top(x, .75, 1) > .8f; stops &= Top(x, 1.21, 2) == 0; }
    { Env a(s, .5f, .5f), b(s, .5f, .5f, 2); a.S(5) = b.S(5) = 1; const auto x = a.Run(.1, 2), y = b.Run(.1, 2), z = a.Run(.1, 2); vary &= x != y && x != z; little &= Top(x, 1.1, 2) == 0 && Top(y, 1.1, 2) == 0; }
  }
  Check("between 0 and 1", range); Check("each reaches the top", full); Check("each ends in silence, on time", ends); Check("no edge is steeper than 1 ms", edge); Check("the same each time", same);
  Check("KEY: the middle goes on, SLAP waits", gated); Check("KEY: the rest comes when the key is let go", lets_go); Check("LOOP: round and round", loops); Check("LOOP: the last round ends", stops);
  Check("VARY: two voices differ, and two notes", vary); Check("VARY: at most twice as long", little);
  srand(1); bool sane = true;
  for (int t = 0; t < 400; ++t) { Env e(0, 1, 0, t); for (int i = 1; i < 7; ++i) e.S(i) = rand() % 4 ? rand() / float(RAND_MAX) : rand() % 2; for (int i = 0; i < 4000; ++i) { if (i % 50 == 0) e.S(1 + rand() % 6) = rand() / float(RAND_MAX); const float x = e.e.Process(e.p, rand() % 500 == 0, rand() % 300 < 290, false, 8, rand() % 100 ? 1 : .01f); sane &= std::isfinite(x) && x >= 0 && x <= 1; }
    Curve q; float w = 0; DrawEnvelope(e.p, 29, &q, &w); sane &= w > 0; }
  Check("any sliders, also while it plays", sane);
  // A voice stays through the pauses, and is free afterwards.
  { std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[ENV1_TYPE] = ENV_SHAPES; p[ENV1_TIME1] = log2f(40) / 8; p[ENV1_TIME2] = (SHAPE_SLAP + .5f) / kNumShapes; p[ENV1_TIME3] = p[ENV1_TIME4] = .5f; p[ENV1_TIME5] = 0; p[ENV1_TIME6] = .5f; p[AMP_FX] = 0;
    float a[kBlock], b[kBlock]; uint8_t on[3] = { 0x90, 60, 110 }, off[3] = { 0x80, 60, 0 }; e->Midi(on, 3); float pause = 0, hit = 0; int at_end = 0;
    for (int i = 0; i < 5 * 4000; ++i) { if (i == 400) e->Midi(off, 3); e->Render(a, b); const float m = fabsf(a[0]); if (i > 2.5 * 4000 && i < 2.7 * 4000) pause = std::max(pause, m); if (i > 2.8 * 4000 && i < 3.2 * 4000) hit = std::max(hit, m); at_end = e->Sounding(); }
    Check("a voice waits through the pause, hits, and is free after it", pause < 1e-3f && hit > .02f && at_end == 0); }
  Check("steps keep their TYPE", LockedValue(ENV1_TYPE, 0) == 0 && LockedValue(ENV1_TYPE, .5f) == 1 && LockedValue(ENV1_TYPE, 1) == 2 && LockedValue(ENV1_TYPE, PlaceOf(ENV1_TYPE, 3)) == 3 && PlaceOf(ENV1_TYPE, 2) == 1);
  for (int type = 0; type < 4; ++type) { Env e(4, .5f, 1); e.p[0] = type; const auto t0 = std::chrono::steady_clock::now(); float sum = 0; for (int i = 0; i < 400000; ++i) sum += e.e.Process(e.p, i == 0, true, false, 8, 1); printf("type %d: %.0f ns a block %s\n", type, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 400000 * 1e9, sum == 1e9f ? "" : ""); }
  return fails;
}
