// BODY: what it does in a voice, and that it is not there when it is off.
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/body.h"
#include "core/bow.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-76s %8.3f %8.3f %s\n", what, a, b, ok ? "" : "FAIL"); fails += !ok; }
static std::vector<float> Hit(int material, float hz, float ring, float hard, double seconds, uint32_t seed = 1, float in = 0) {
  Body b; b.Init(seed); b.Set(material, hz, ring, .6f); if (!in) b.Strike(.8f, hard, .25f);
  std::vector<float> y; double ph = 0; for (int i = 0; i < seconds * 4000; ++i) { float x[12]; for (float& v : x) { v = in * float(sin(ph)); ph += 2 * M_PI * hz / 48000; } b.Process(x, 1, 12); y.insert(y.end(), x, x + 12); }
  return y;
}
static double Level(const std::vector<float>& y, double from, double to) { double s = 0; for (int i = int(from * 48000); i < int(to * 48000); ++i) s += y[i] * y[i]; return 10 * log10(s / ((to - from) * 48000) + 1e-15); }
static double At(const std::vector<float>& y, double hz) { double c = 0, s = 0; for (size_t i = 0; i < 24000; ++i) { const double w = .5 - .5 * cos(2 * M_PI * i / 24000); c += w * y[i + 1000] * cos(2 * M_PI * hz * i / 48000); s += w * y[i + 1000] * sin(2 * M_PI * hz * i / 48000); } return hypot(c, s); }
int main() {
  Check("nothing by itself: new sounds and old songs have no BODY", kParams[BODY_TYPE].def == 0 && MissingOf(0, BODY_TYPE) == 0);
  const char* const names[] = { "", "WOOD", "CLAY", "METAL", "WIRE", "MUSIC BOX" };
  double rings[kNumBodies];
  for (int m = BODY_WOOD; m < BODY_BOWED; ++m) {
    const std::vector<float> y = Hit(m, 220, 1, .5f, 4); char t[80];
    double best = 0, at = 0; for (double f = 200; f < 242; f += .25) { const double a = At(y, f); if (a > best) { best = a; at = f; } }
    snprintf(t, 80, "%s: in tune (the hit itself starts a little sharp)", names[m]); Check(t, fabs(at / 220 - 1) < (m == BODY_CLAY ? .02 : .006), at);
    rings[m] = Level(y, .5, .6) - Level(y, 0, .1);
    const double late = m == BODY_TINE ? .8 : .2, s = Level(Hit(m, 220, .25f, .5f, 1), late, late + .1), l = Level(Hit(m, 220, 4, .5f, 1), late, late + .1); snprintf(t, 80, "  RING is how long"); Check(t, l > s + 10, s, l);
    double top = 0; for (float hz : { 30.f, 110.f, 220.f, 1000.f, 4000.f }) for (float v : Hit(m, hz, 4, 1, 3, 2, 1)) top = std::max(top, double(fabsf(v))); Check("  a steady loud tone in tune does not make it explode", top < 4 && top > .1, top);
  }
  Check("metal rings longer than wood", rings[3] > rings[1] + 10, rings[1], rings[3]);
  // BOWED: whatever the knobs and the note, the string speaks, in tune, and is about as loud.
  { double off = 0, lo = 99, hi = -99, top = 0; uint32_t s = 5; const auto R = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) * (1.0f / 16777216); };
    for (int k = 0; k < 60; ++k) {
      Bow* b = new Bow; b->Init(k); const float note = 24 + 60 * R(), hz = 440 * exp2f((note - 69) / 12); const Bow::Knobs w = { hz, exp2f(4 * R() - 2), R(), .6f * R(), R(), .5f * R(), .3f + .7f * R(), true };
      std::vector<float> y; b->Stroke(); for (int i = 0; i < 5000; ++i) { float x[12] = { 0 }; b->Process(w, x, 1, 12); y.insert(y.end(), x, x + 12); } delete b;
      const int n = 24000, from = 30000; double best = -1, at = 0; const double d = 48000 / hz;      // how well it repeats after one period
      for (double c = -60; c <= 60; c += 2) { const double l = d * exp2(-c / 1200); const int i = int(l); const double t = l - i; double xy = 0, xx = 0, yy = 0; for (int j = from; j < from + n; j += 2) { const double u = y[j], v = y[j - i] + t * (y[j - i - 1] - y[j - i]); xy += u * v; xx += u * u; yy += v * v; } const double q = xy / sqrt(xx * yy + 1e-20); if (q > best) { best = q; at = c; } }
      off = std::max(off, fabs(at)); if (best < .7) off = 99; const double l = Level(y, .6, 1.2) - 20 * log10(.13 + .87 * w.speed); lo = std::min(lo, l); hi = std::max(hi, l); for (float v : y) top = std::max(top, double(fabsf(v)));
    }
    Check("BOWED: 60 chance settings, all speak and are in tune (cents)", off <= 12, off); Check("  about as loud (dB between the softest and the loudest), and no peaks", hi - lo < 11 && top < 3, hi - lo, top); }
  { std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[MUL_A] = p[MUL_B] = 0; float l[12], r[12]; double a[2];
    for (int k = 0; k < 2; ++k) { e->params(0)[BODY_TYPE] = k ? BODY_WOOD : 0; const uint8_t on[3] = { 0x90, 50, 100 }, off[3] = { 0x80, 50, 0 }; e->Midi(on, 3); double s = 0; for (int i = 0; i < 2000; ++i) { e->Render(l, r); for (float v : l) s += v * v; } e->Midi(off, 3); for (int i = 0; i < 8000; ++i) e->Render(l, r); a[k] = s; }
    Check("in a voice without oscillators only BODY sounds", a[0] < 1e-6 && a[1] > .1, a[0], a[1]); }
  { std::vector<float> h(kNumHost), to(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, q; FromHost(i, &k, &q); h[i] = to[i] = DefaultOf(k, q); }
    bool there = true; for (int k = 0; k < kNumParts; ++k) for (int q = BODY_TYPE; q < VOICE_TOTAL; ++q) { int a, b; FromHost(HostIndex(k, q), &a, &b); there &= a == k && b == q; }
    Check("every part has its own", there && HostIndex(7, VOICE_TOTAL - 1) == kTotalAt - 1);
    h[HostIndex(0, BODY_TYPE)] = BODY_CLAY; h[HostIndex(0, BODY_RING)] = .8f; std::string text = WriteSound(h.data(), 0); const bool read = ReadSound(text, 0, to.data()) && to[HostIndex(0, BODY_TYPE)] == BODY_CLAY && to[HostIndex(0, BODY_RING)] == .8f;
    const size_t at = text.find("BODY_TYPE"); if (at != std::string::npos) text.erase(at, text.find('\n', at) + 1 - at); Check("a SOUND keeps it, and one from before has none", read && at != std::string::npos && ReadSound(text, 0, to.data()) && to[HostIndex(0, BODY_TYPE)] == 0); }
  printf("%s\n", fails ? "FAILED" : "all good"); return fails;
}
