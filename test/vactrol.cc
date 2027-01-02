// The vactrol as a circuit: old sounds keep the one of Streams, every setting comes to an end, hits follow velocity and material.
#include <cmath>
#include <cstdio>
#include <vector>
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-70s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
struct Heard { double peak, rms, end, bright; bool bad; };
static Heard Play(const std::vector<Setting>& set, int velocity, double seconds, double on = .03, int note = 48) {
  Engine e; for (int i : { FX_REVERB, FX_FEEDBACK, AMP_FX, AMP_SPREAD, OSC_A_DRIFT }) e.Set(i, 0);
  e.Set(AMP_TYPE, 1); e.Set(AMP_VEL, 1); e.Set(MUL_A, .8f); e.Set(FILTER_ENV, 0); e.Set(FILTER_FREQ, .85f);
  for (const Setting& s : set) e.Set(HostIndex(0, s.param), s.value);
  uint8_t m[3] = { 0x90, uint8_t(note), uint8_t(velocity) }; e.Midi(m, 3);
  Heard h = { 0, 0, 0, 0, false }; float a[kBlock], b[kBlock]; double last = 0, rise = 0; const int n = int(seconds * 4000), off = int(on * 4000);
  for (int i = 0; i < n; ++i) {
    if (i == off) { m[0] = 0x80; e.Midi(m, 3); }
    e.Render(a, b);
    for (float x : a) { if (!std::isfinite(x)) h.bad = true; h.peak = fmax(h.peak, fabs(x)); h.rms += x * x; rise += (x - last) * (x - last); last = x; if (i > n - 200) h.end = fmax(h.end, fabs(x)); }
  }
  h.bright = rise / (h.rms + 1e-12); h.rms = sqrt(h.rms / (n * kBlock)); return h;
}
int main() {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  Check("a song or sound that does not name it has ORIGINAL", MissingOf(0, AMP_VACTROL) == VACTROL_ORIGINAL && DefaultOf(0, AMP_VACTROL) == CELLS_BOTH);
  { std::vector<float> h(kNumHost); for (int i = 1; i < kNumPresets; ++i) { LoadSound(i, 2, h.data()); bool own = false; for (const Setting* s = kPresets[i].set; s->param >= 0; ++s) own |= s->param == AMP_VACTROL && s->value > 0; if (!own && h[HostIndex(2, AMP_VACTROL)] != 0) Check(kPresets[i].name, false); } Check("the older factory sounds have it too", true); }
  for (int on = VACTROL_BOTH; on <= CELLS_FILTER; ++on) for (float reso : { 0.0f, .8f, 1.0f }) for (float mode : { 0.0f, .5f, 1.0f }) for (float material : { 0.0f, 1.0f }) {
    const Heard h = Play({ { AMP_VACTROL, float(on) }, { FILTER_RESO, reso }, { FILTER_MODE, mode }, { AMP_MATERIAL, material }, { AMP_RESPONSE, .5f }, { AMP_HIT, 1 } }, 110, 5);
    char t[80]; snprintf(t, 80, "works on %d, reso %.1f, mode %.1f, material %.0f: sounds and ends", on, reso, mode, material);
    if (h.bad || h.peak < .01 || h.peak > 1 || h.end > 1e-4) { printf("peak %.3f end %.6f\n", h.peak, h.end); Check(t, false); }
  }
  Check("every setting sounds, and ends", fails == 0);
  for (int on : { int(VACTROL_BOTH), int(CELLS_BOTH) }) {
  printf("%s\n", on == CELLS_BOTH ? "the second circuit" : "the first circuit");
  const std::vector<Setting> hit = { { AMP_VACTROL, float(on) }, { AMP_HIT, 1 }, { AMP_ENV, 0 }, { AMP_RESPONSE, .4f } };
  auto with = [&](int p, float v) { std::vector<Setting> s = hit; s.push_back({ short(p), v }); return s; };
  const Heard loud = Play(hit, 120, 1), soft = Play(hit, 40, 1);
  printf("velocity 120: %.4f brightness %.5f   40: %.4f, %.5f\n", loud.rms, loud.bright, soft.rms, soft.bright);
  Check("a soft hit is quieter and darker", soft.rms < .6 * loud.rms && soft.bright < .7 * loud.bright);
  const Heard clay = Play(with(AMP_MATERIAL, 0), 110, 1), glass = Play(with(AMP_MATERIAL, 1), 110, 1);
  printf("material 0: %.4f, %.5f   1: %.4f, %.5f\n", clay.rms, clay.bright, glass.rms, glass.bright);
  Check("soft material is darker", clay.bright < .8 * glass.bright);
  Check("without HIT and envelope it stays shut", Play(with(AMP_HIT, 0), 120, 1).peak < 1e-3);
  }
  // The second circuit from clay to ringing: each step is brighter and longer than the one before, and none falls out in level.
  for (float reso : { .1f, .35f, .6f }) {
    std::vector<Heard> h; for (int i = 0; i <= 8; ++i) h.push_back(Play({ { AMP_VACTROL, CELLS_BOTH }, { AMP_HIT, 1 }, { AMP_ENV, 0 }, { AMP_RESPONSE, .45f }, { FILTER_RESO, reso }, { AMP_MATERIAL, i / 8.0f } }, 110, 1.5));
    bool up = true, loud = true; for (int i = 0; i < 9; ++i) { printf("%.3f/%.3f/%.5f ", h[i].rms, h[i].peak, h[i].bright); if (i) up &= h[i].rms > h[i - 1].rms; loud &= h[i].peak > .35 * h[8].peak; } puts("");
    Check("MATERIAL has no dull spot", up && loud);
  }
  // Traps: after many hits the cell lingers.
  { Gate once, often; once.Init(0); often.Init(0); for (int i = 0; i < 4000; ++i) { if (i == 3600) once.Hit(1, .004f); if (i % 400 == 0) often.Hit(1, .004f); once.Light(0, 1, 20, 1, 1 / 4000.0f); often.Light(0, 1, 20, 1, 1 / 4000.0f); }
    printf("light after one hit %.5f, after ten %.5f\n", once.n(), often.n()); Check("many hits linger longer than one", often.n() > 2 * once.n()); }
  { bool same = true; for (int i = 0; i < kNumVactrols; ++i) same &= LockedValue(AMP_VACTROL, PlaceOf(AMP_VACTROL, float(i))) == i; same &= LockedValue(AMP_VACTROL, 1 / 3.0f) == 1 && LockedValue(AMP_VACTROL, 1) == 3; Check("steps keep their choice, old songs theirs", same); }
  printf("%d failures\n", fails); return fails != 0;
}
