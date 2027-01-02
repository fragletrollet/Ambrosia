// SHOAL: the right pitch and nothing that doesn't belong to it, a top without edges, a slow GATHER, no clicks, and songs that keep it.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>
#include "core/banks.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "core/shoal.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
using namespace xxl;
typedef std::vector<float> Sound;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-4s %s  %.4g %.4g\n", ok ? "ok" : "FAIL", what, a, b); fails += !ok; }
static double Level(const Sound& x) { double s = 1e-20; for (float v : x) s += v * v; return 10 * log10(s / x.size()); }
static double Tone(const Sound& x, double hz, double from = .5) { std::complex<double> z = 0; const int a = int(from * 48000), n = 24000; for (int i = 0; i < n; ++i) { const double u = 2 * M_PI * i / n; z += double(x[a + i]) * (.42 - .5 * cos(u) + .08 * cos(2 * u)) * std::polar(1.0, -2 * M_PI * hz * i / 48000); } return 2 * std::abs(z) / n / .42; }
// With what is beside it: every sine sways a little.
static double Around(const Sound& x, double hz) { double s = 0; for (int j = -6; j <= 6; ++j) s += pow(Tone(x, hz + 2 * j), 2); return sqrt(s / 1.727); }
static double Jump(const Sound& x) { double s = 0; for (size_t i = 2; i < x.size(); ++i) s = std::max(s, double(fabsf(x[i] - 2 * x[i - 1] + x[i - 2]))); return s; }
struct One { std::unique_ptr<Shoal> v{new Shoal}; ShoalKnobs k = { 60, 0, 1, 0, 0, .5f, .8f, true }; Sound out; One() { v->Init(77); }
  void Run(double s) { float x[kBlock]; for (int i = 0; i < int(s * 4000); ++i) { v->Process(k, x); k.strike = false; out.insert(out.end(), x, x + kBlock); } } };
struct Rig { std::unique_ptr<Engine> e{new Engine}; float* p; Sound out;
  Rig() { static const WaveSet w = ReadyBanks(); e->SetWaves(&w); p = e->params(0); p[OSC_A_DRIFT] = p[OSC_B_DRIFT] = 0; p[FILTER_FREQ] = 1; p[FILTER_ENV] = 0; p[AMP_FX] = 0; p[AMP_SPREAD] = 0; p[ENV1_TIME1] = 0; p[ENV1_TIME3] = 1; p[OSC_A_RADIO] = kShoal; p[OSC_A_TIMBRE] = .9f; p[OSC_A_MORPH] = 0; p[MUL_A] = 1; p[MUL_B] = 0; }
  void Key(int n, bool on = true) { uint8_t m[3] = { uint8_t(on ? 0x90 : 0x80), uint8_t(n), 100 }; e->Midi(m, 3); }
  void Run(double s) { float a[kBlock], b[kBlock]; for (int i = 0; i < int(s * 4000); ++i) { e->Render(a, b); out.insert(out.end(), a, a + kBlock); } } };

int main() {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  for (int n : { 33, 60, 93 }) { One o; o.k.note = float(n); o.Run(1.1); const double f = 440 * exp2((n - 69) / 12.0), a = Around(o.out, f); double worst = 0, top = 0;
    for (int k = 2; k * f < 15000; k = k * 3 / 2 + 1) worst = std::max(worst, fabs(20 * log10(Around(o.out, k * f) * k / a))); for (int k = 1; k * f < 23900; ++k) if (k * f > 20700) top = std::max(top, Tone(o.out, k * f));
    Check("harmonics up to 15 kHz are those of a saw, dB off, and above 20.7 kHz, dB", worst < 4 && 20 * log10(top + 1e-9) < -85, worst, 20 * log10(top + 1e-9)); }
  { One a, b; a.k.chord = b.k.chord = .7f; b.k.gather = 1; for (One* o : { &a, &b }) { o->k.note = 69; o->Run(.3); }
    Check("GATHER doesn't touch a short note", b.v->gathered() < .13, b.v->gathered()); b.Run(5.2);
    // The fifth harmonic of A4, C#7, goes to C7 in MINOR 9, and the seventh to G7.
    Check("  a long one gets to the chord: C7 and G7", Tone(b.out, 2093, 4.8) + Tone(b.out, 3136, 4.8) > .02, Tone(b.out, 2093, 4.8), Tone(b.out, 3136, 4.8)); Check("  and keeps its lowest sine", Tone(b.out, 440, 4.8) > .2, Tone(b.out, 440, 4.8)); }
  { One a; a.k.note = 33; a.k.gather = 1; a.Run(2); Check("  low notes take three times as long", a.v->gathered() < .26, a.v->gathered()); }
  { One o; o.k.note = 48; o.k.water = 1; o.Run(1); double low = 99, high = -99; for (int i = 0; i < 12; ++i) { o.out.clear(); o.Run(.25); const double l = Level(o.out); low = std::min(low, l); high = std::max(high, l); } Check("WATER stays as loud, dB: softest and loudest quarter of a second", low > -30 && high < -5, low, high); }
  // Any knob, any time.
  { One o; double top = 0; bool bad = false; srand(2); const auto r = [] { return rand() / float(RAND_MAX); };
    for (int i = 0; i < 4000; ++i) { o.k = { r() * 140 - 5, r(), r(), r(), r(), r(), r(), rand() % 3 == 0 }; if (rand() % 20 == 0) o.v->Reset(); o.out.clear(); o.Run(.005); for (float x : o.out) { bad |= !std::isfinite(x); top = std::max(top, double(fabsf(x))); } } Check("4000 throws of dice: every sample is a number, the loudest", !bad && top < 6, top); }
  // In the instrument.
  { Rig r; r.Key(69); r.Run(1.1); const double a = Around(r.out, 440); double worst = 0; for (int k : { 2, 5, 11, 23 }) worst = std::max(worst, fabs(20 * log10(Around(r.out, 440 * k) * k / a))); Check("through the voice: level, and how far the harmonics up to 10 kHz are off, dB", a > .01 && worst < 4, a, worst); }
  { Rig r; r.p[OSC_A_TIMBRE] = .2f; r.Key(57); r.Run(.6); r.out.clear(); r.Run(.3); const double still = Jump(r.out); r.out.clear(); for (int i = 0; i < 30; ++i) { r.p[OSC_A_HARMONICS] = .2f * (i % 5); r.p[OSC_A_MORPH] = i & 1; r.p[OSC_A_DECAY] = i % 3 * .5f; r.Run(.05); } Check("CHORD, GATHER and WATER turned at once: no click", Jump(r.out) < 5 * still, still * 1e4, Jump(r.out) * 1e4); }
  { Rig r; r.p[OSC_B_MODEL] = 2; r.p[OSC_B_TIMBRE] = 0; r.p[OSC_A_FM] = .4f; r.p[OSC_A_FM_SRC] = SRC_OSC_B; r.p[OSC_B_TUNE] = 7; r.Key(57); r.Run(1.1); Check("FM by the other oscillator at audio rate: a new tone beside the harmonics", Tone(r.out, 329.63 * 2 - 220) > .003, Tone(r.out, 329.63 * 2 - 220)); }
  { std::vector<float> h(kNumHost); LoadSound(1, 2, h.data()); h[HostIndex(2, OSC_B_RADIO)] = kShoal; std::vector<float> g(kNumHost); LoadSound(1, 2, g.data()); Check("a SOUND keeps it", ReadSound(WriteSound(h.data(), 2), 2, g.data()) && g[HostIndex(2, OSC_B_RADIO)] == kShoal); }
  for (int voices : { 16, 32 }) { double worst = 1e9; for (int again = 0; again < 3; ++again) { Rig r; for (float* q = r.p; q; q = nullptr) { q[VOICE_TOTAL] = voices == 32; q[VOICE_COUNT] = 16; q[OSC_A_TIMBRE] = 1; q[OSC_A_MORPH] = 1; q[OSC_A_DECAY] = 1; } for (int i = 0; i < voices; ++i) r.Key(33 + i); r.Run(.1); const auto t = std::chrono::steady_clock::now(); r.Run(1); worst = std::min(worst, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 100); }
    Check(voices == 16 ? "% of a core, 16 low voices wide open, the whole instrument" : "  32 voices", worst < 300, worst); }
  printf(fails ? "%d WRONG\n" : "shoal ok\n", fails);
  return fails != 0;
}
