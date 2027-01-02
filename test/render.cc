// Plays notes through the engine, checks level, tuning and stability, and writes raw stereo floats.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "core/piano.h"
#include "core/banks.h"
#include "core/engine.h"
#include "core/presets.h"
using namespace xxl;
static int Find(const char* s) { int part = 0; if (s[0] == 'P' && s[1] >= '1' && s[1] <= '8' && s[2] == '_') { part = s[1] - '1'; s += 3; } for (int i = 0; i < NUM_PARAMS; ++i) if (!strcmp(kParams[i].symbol, s)) return HostIndex(part, i); fprintf(stderr, "no %s\n", s); exit(1); }
struct Synth : Engine { Synth() { static const WaveSet w = ReadyBanks(); SetWaves(&w); SetPianos(&BuiltInPianos()); } };      // with the banks and the pianos
struct Result { double peak, rms, tail, load; bool bad; };
static Result Play(Engine& e, std::vector<int> notes, double on, double total, const char* file) {
  Result r = { 0, 0, 0, 0, false }; float a[kBlock], b[kBlock];
  FILE* f = file ? fopen(file, "wb") : NULL;
  for (int n : notes) { uint8_t m[3] = { 0x90, uint8_t(n), 100 }; e.Midi(m, 3); }
  const int blocks = int(total * 4000), off = int(on * 4000); double sum = 0;
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < blocks; ++i) {
    if (i == off) for (int n : notes) { uint8_t m[3] = { 0x80, uint8_t(n), 0 }; e.Midi(m, 3); }
    e.Render(a, b);
    for (int k = 0; k < kBlock; ++k) {
      if (!std::isfinite(a[k]) || !std::isfinite(b[k])) r.bad = true;
      const double p = std::max(fabs(a[k]), fabs(b[k]));
      r.peak = std::max(r.peak, p); sum += a[k] * a[k]; if (i > blocks - 400) r.tail = std::max(r.tail, p);
      if (f) { fwrite(a + k, 4, 1, f); fwrite(b + k, 4, 1, f); }
    }
  }
  r.load = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / total;
  r.rms = sqrt(sum / (blocks * kBlock)); if (f) fclose(f);
  return r;
}
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
int main(int c, char** v) {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);   // no denormals, like the plugin
#endif
  if (c > 2) {     // render file.raw on total notes(comma) NAME=value ...
    Synth e; std::vector<int> n; char* s = strtok(v[4], ","); while (s) { n.push_back(atoi(s)); s = strtok(NULL, ","); }
    for (int i = 5; i < c; ++i) { char* q = strchr(v[i], '='); *q = 0; e.Set(Find(v[i]), atof(q + 1)); }
    Result r = Play(e, n, atof(v[2]), atof(v[3]), v[1]);
    printf("peak %.3f rms %.4f tail %.6f load %.1f%% %s\n", r.peak, r.rms, r.tail, r.load * 100, r.bad ? "NOT FINITE" : "");
    return 0;
  }
  int fails = 0;
  for (int m = 0; m < 24; ++m) {
    Synth e; e.params(0)[OSC_A_MODEL] = m; e.params(0)[FX_REVERB] = 0; e.params(0)[FX_FEEDBACK] = 0;
    Result r = Play(e, { 36, 48, 55, 60 }, .5, 3, NULL);
    const bool ok = !r.bad && r.peak > .01 && r.peak <= 1 && r.tail < 1e-3; fails += !ok;
    printf("%-16s peak %.3f rms %.4f tail %.6f load %.1f%% %s\n", kModelNames[m], r.peak, r.rms, r.tail, r.load * 100, ok ? "" : "FAIL");
  }
  for (int i = 0; i < kNumPresets; ++i) {
    Synth e; LoadPreset(i, e.params(0)); e.params(0)[AMP_VACTROL] = 0; e.SetStations(&BuiltInStations()); for (const Setting* q = kPresets[i].set; q->param >= 0; ++q) e.params(0)[q->param] = q->value; Result r = Play(e, { 48, 55, 60, 64 }, 1.5, 4, NULL);
    if (!r.bad && r.peak <= .1) r = Play(e, { 48, 55, 60, 64 }, 12, 12, NULL);      // one that swells for many seconds
    const bool ok = !r.bad && r.peak > .04;      // the list brings it up by SOUND LEVEL
    fails += !ok;
    printf("preset %-16s peak %.3f rms %.4f tail %.5f load %.1f%% %s\n", kPresets[i].name, r.peak, r.rms, r.tail, r.load * 100, ok ? "" : "FAIL");
  }
  for (int i = 1; i < NumSetups(); ++i) {      // factory setups, played by their own sequencers
    Synth e; e.SetStations(&BuiltInStations(SetupStations(i))); std::vector<float> h(kNumHost); Bank b; LoadSetup(i, h.data(), &b); for (int k = 0; k < kNumParts; ++k) e.pattern(0, k) = b.Get(0, k); int used = 0;
    for (int k = 0; k < kNumHost; ++k) e.Set(k, h[k]);
    for (int k = 0; k < kNumParts; ++k) used += int(h[HostIndex(k, VOICE_COUNT)]);
    char f[32]; snprintf(f, 32, "setup%d.raw", i);
    Result r = Play(e, {}, 1, 8, f); const bool ok = !r.bad && r.peak > .05 && r.peak < 1 && used <= kNumVoices; fails += !ok;
    printf("setup %-20s %d voices, peak %.3f rms %.4f load %.1f%% %s\n", SetupName(i), used, r.peak, r.rms, r.load * 100, ok ? "" : "FAIL");
  }
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (HostIndex(part, p) != i || (part && !IsPartParam(p))) { ++fails; printf("index %d wrong\n", i); } }
  srand(1);
  Synth e;
  for (int t = 0; t < 60; ++t) {   // random patches, one after another in the same engine
    for (int i = 0; i < NUM_PARAMS; ++i) {
      const ParamInfo& p = kParams[i]; e.params(0)[i] = p.min + (p.max - p.min) * (rand() / float(RAND_MAX));
      if (IsStepped(p.kind)) e.params(0)[i] = roundf(e.params(0)[i]);
    }
    Result r = Play(e, { 30 + rand() % 60, 30 + rand() % 60, 30 + rand() % 60 }, .3, .6, NULL);
    if (r.bad || r.peak > 1.0001) { ++fails; printf("random patch %d: peak %f %s\n", t, r.peak, r.bad ? "NOT FINITE" : ""); }
  }
  { Synth f; f.params(0)[OSC_B_MODEL] = 4; f.params(0)[MUL_B] = .5; std::vector<int> n; for (int i = 0; i < 16; ++i) n.push_back(36 + 3 * i);
    Result r = Play(f, n, 3, 3, NULL); printf("16 voices, two oscillators: load %.1f%% of one core, peak %.3f\n", r.load * 100, r.peak); }
  printf("%d failures\n", fails); return fails != 0;
}
