// DRY MIX of FILTER 1: absent at 0, flat at 100 %, a notch at every MODE between low pass and high pass, and in the vactrol modes it ends with the note.
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine.h"
#include "stmlib/utils/random.h"
#include "core/gate.h"
#include "core/dry_mix.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "model/analog.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-86s %9.3f %9.3f %s\n", what, a, b, ok ? "" : "FAIL"); fails += !ok; }
typedef std::vector<float> Sound;
static double Db(double x) { return 20 * log10(x + 1e-9); }
static double Tone(const Sound& y, double w, size_t from) { double c = 0, s = 0; const size_t n = y.size() - from; for (size_t i = 0; i < n; ++i) { const double h = .5 - .5 * cos(2 * M_PI * i / n); c += h * y[from + i] * cos(w * i); s += h * y[from + i] * sin(w * i); } return 4 * hypot(c, s) / n; }
// The Blades filter at 1 kHz. Quiet, so that neither the folder nor the diodes do anything. In dB against the open path.
static double Blades(double hz, float mode, float reso, float mix, double* out = nullptr) {
  AnalogVoice a; a.Init(); ToAnalog t; for (float& p : t.post) p = 1; t.cutoff = 1000; t.resonance = reso; t.drive = .5f; t.fold = 0; t.mode = mode; t.dry = mix; t.left = t.right = 1; t.send = 0;
  Sound y; float l[kBlock], r[kBlock]; const double w = 2 * M_PI * hz / kRate; for (int b = 0; b < 1600; ++b) { for (int i = 0; i < kBlock; ++i) t.audio[i] = .02f * float(sin(w * (b * kBlock + i))); a.Process(t, l, r); y.insert(y.end(), l, l + kBlock); }
  const double v = Db(Tone(y, w, 9600)); if (out) *out = v; return v;
}
// The same for the two vactrol circuits, lit at 1 kHz.
template <class F> static double Lit(double hz, float mode, float reso, float mix, int late) {
  F f; f.Init(0); DryMix d; d.Off(); for (int i = 0; i < 8000; ++i) f.Light(1000 / 16000.f, 1, 20, 0, 1.f / 4000);
  Sound y; const double w = 2 * M_PI * hz / (2 * kRate); float x[2 * kBlock], in[2 * kBlock];
  for (int b = 0; b < 1600; ++b) { f.Set({ 16000, reso, mode, 5e6f }, 4 * kRate); for (int i = 0; i < 2 * kBlock; ++i) in[i] = x[i] = .02f * float(sin(w * (b * 2 * kBlock + i))); f.Process(x, 2 * kBlock, 1, .5f); float g, k; f.Poles(&g, &k); d.Process(in, x, 2 * kBlock, mix, 1, 1, g, k, late); y.insert(y.end(), x, x + 2 * kBlock); }
  return Db(Tone(y, w, 19200) / .02);
}
// The deepest place of a curve, and the MIX and the frequency it is at.
struct Deep { double db, mix, hz; };
template <class G> static Deep Deepest(G at) {
  Deep d = { 99, 0, 0 }; const auto Try = [&](double m, double f) { if (m <= 0 || m >= 1) return; const double v = at(f, float(m)); if (v < d.db) d = { v, m, f }; };
  for (double m = .1; m < .95; m += .1) for (double f = 400; f < 2600; f *= 1.15) Try(m, f);
  for (double s = .05, q = .07; s > .0004; s *= .6, q *= .6) { const Deep o = d; for (int i = -1; i < 2; ++i) for (int j = -1; j < 2; ++j) if (i || j) Try(o.mix + i * s, o.hz * (1 + j * q)); }
  return d;
}
static double Level(const Sound& y, double from, double to) { double s = 0; for (size_t i = size_t(from * kRate); i < size_t(to * kRate); ++i) s += y[i] * y[i]; return 10 * log10(s / ((to - from) * kRate) + 1e-15); }
static Sound Note(void (*set)(float* p), double off = 1, double all = 4) {
  stmlib::Random::Seed(1);      // two of the same are then the same
  std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[FX_REVERB] = 0; p[AMP_FX] = 0; p[ENV1_TIME3] = 1; p[ENV1_TIME4] = .2f; set(p);
  float l[kBlock], r[kBlock]; Sound y; const uint8_t on[3] = { 0x90, 48, 110 }, no[3] = { 0x80, 48, 0 }; e->Midi(on, 3); const int n = int(all * 4000); for (int i = 0; i < n; ++i) { if (i == int(off * 4000)) e->Midi(no, 3); e->Render(l, r); y.insert(y.end(), l, l + kBlock); } return y;
}
static float g_mix, g_mode; static int g_circuit;

int main() {
  // The Blades filter
  const double open = Blades(100, 0, .2f, 0);
  { double lo = 99, hi = -99; for (float mode : { 0.f, .5f, 1.f }) for (double f : { 60., 300., 1000., 3000., 9000. }) { const double v = Blades(f, mode, .2f, 1) - open; lo = std::min(lo, v); hi = std::max(hi, v); } Check("100 %: flat, as loud as the pass band (dB)", lo > -1 && hi < 1, lo, hi); }
  for (float mode : { .25f, .5f, .75f }) for (float reso : { .1f, .35f }) { const Deep d = Deepest([&](double f, float m) { return Blades(f, mode, reso, m) - open; }); char t[99]; snprintf(t, 99, "MODE %.0f %%, RESO %.0f %%: notch (dB, MIX). At %.0f Hz with the cutoff at 1000", mode * 100, reso * 100, d.hz); Check(t, d.db < -40, d.db, d.mix); }
  for (float reso : { .2f, .45f, .7f }) { Deep d = { 99, 0, 0 }; for (double f = 1000; f < 2500; f *= 1.03) { const double v = Blades(f, 0, reso, .5f) - open; if (v < d.db) d = { v, .5, f }; } char t[99]; snprintf(t, 99, "low pass, RESO %.0f %%, MIX 50 %%: dip (dB, Hz)", reso * 100); Check(t, d.db < (reso > .6f ? -12 : reso > .4f ? -8 : -2), d.db, d.hz); }
  // The vactrol circuits
  for (int second = 0; second < 2; ++second) { const auto At = [&](double f, float mode, float reso, float m) { return second ? Lit<Gate>(f, mode, reso, m, 2) : Lit<VactrolFilter>(f, mode, reso, m, 0); };
    double lo = 99, hi = -99; for (double f : { 60., 300., 1000., 3000., 9000. }) { const double v = At(f, 0, .6f, 1); lo = std::min(lo, v); hi = std::max(hi, v); } Check(second ? "second vactrol: 100 % is flat (dB)" : "first vactrol: 100 % is flat (dB)", lo > -.5 && hi < .5, lo, hi);
    Check("  0 %: the low pass has the same level in its pass band (dB)", fabs(At(60, 0, .6f, 0)) < .5, At(60, 0, .6f, 0));
    for (float mode : { .25f, .5f, .75f }) { const Deep d = Deepest([&](double f, float m) { return At(f, mode, .6f, m); }); char t[99]; snprintf(t, 99, "  MODE %.0f %%: notch (dB, MIX). At %.0f Hz, lit to 1000", mode * 100, d.hz); Check(t, d.db < -30, d.db, d.mix); } }
  // In the whole voice: with a note, and two seconds after it
  for (int c : { int(VACTROL_ORIGINAL), int(VACTROL_BOTH), int(VACTROL_FILTER), int(CELLS_BOTH), int(CELLS_VOLUME), int(CELLS_FILTER) }) for (float mode : { 0.f, .5f, 1.f }) {
    g_circuit = c; g_mode = mode; static double plain, loud; double worst = -200, least = 99, most = -99;
    for (float m : { 0.f, .5f, 1.f }) { g_mix = m; const Sound y = Note([](float* p) { p[AMP_TYPE] = 1; p[AMP_VACTROL] = g_circuit; p[AMP_MEMORY] = 0; p[AMP_RESPONSE] = .3f; p[FILTER_MODE] = g_mode; p[FILTER_DRY] = g_mix; });
      const double sounds = Level(y, .3, 1), after = Level(y, 3, 3.5); if (m == 0) { plain = after; loud = sounds; } worst = std::max(worst, std::max(-80., after - sounds) - std::max(-80., plain - loud)); least = std::min(least, sounds); most = std::max(most, sounds); }
    char t[99]; snprintf(t, 99, "circuit %d, MODE %.0f %%: falls after the note as far as filtered only (dB). Level", c, mode * 100); Check(t, worst < 3 && least > -50, worst, most - loud); }
  // Turning it in a held tone makes no click, and it can be modulated
  { std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[FX_REVERB] = 0; p[AMP_FX] = 0; p[OSC_A_MODEL] = 1; p[OSC_A_HARMONICS] = p[OSC_A_TIMBRE] = 0; p[FILTER_FREQ] = .5f; p[ENV1_TIME3] = 1; p[FILTER_ENV] = 0; p[OSC_A_MODEL] = 2; p[OSC_A_TUNE] = -12; float l[kBlock], r[kBlock]; const uint8_t on[3] = { 0x90, 40, 110 }; e->Midi(on, 3); double rest = 0, moved = 0; float a = 0, b = 0;
    for (int i = 0; i < 12000; ++i) { if (i == 2000) p[FILTER_DRY] = 1; if (i >= 6000 && i % 1000 == 0) p[FILTER_DRY] = i / 1000 % 2 ? 1 : 0; e->Render(l, r); for (int k = 0; k < kBlock; ++k) { if (i > 3000) (i < 6000 ? rest : moved) = std::max(i < 6000 ? rest : moved, double(fabsf(l[k] - 2 * a + b))); b = a; a = l[k]; } } Check("from 0 to 100 % at once in a held tone: no click (sharpest bend before, during)", moved < 2 * rest + .002, rest, moved); }
  { int at = 0; for (int i = 0; i < kNumDestinations; ++i) if (kDestinations[i].param == FILTER_DRY) at = i; static int dst; dst = at; Check("the destination is 203", at == 203, at);
    const Sound a = Note([](float* p) { p[SLOT1_SRC] = SRC_LFO1; p[SLOT1_DST] = 1; p[SLOT1_AMT] = 0; }, 1, 1.5), z = Note([](float*) {}, 1, 1.5), b = Note([](float* p) { p[SLOT1_SRC] = SRC_LFO1; p[SLOT1_DST] = float(dst); p[SLOT1_AMT] = .5f; }, 1, 1.5), c = Note([](float* p) { p[SLOT1_SRC] = SRC_LFO1; p[SLOT1_DST] = float(dst); p[SLOT1_AMT] = 0; }, 1, 1.5); Check("a line of the matrix moves it", a != b, a == b); Check("  and a line at 0 changes nothing", a == z && c == z); }
  { bool there = true; for (int k = 0; k < kNumParts; ++k) { int a, b; FromHost(HostIndex(k, FILTER_DRY), &a, &b); there &= a == k && b == FILTER_DRY; } Check("every part has its own, and it is the last of the list", there && IsPartParam(FILTER_DRY) && IsLockable(FILTER_DRY) && !IsShared(FILTER_DRY) && HostIndex(7, FILTER_DRY) == kNumHost - 1 && HostIndex(0, FRAME_TUNING) == HostIndex(0, FILTER_DRY) - 1);
    Check("new sounds and old songs have it at 0", kParams[FILTER_DRY].def == 0 && MissingOf(0, FILTER_DRY) == 0);
    Sound h(kNumHost), to(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, q; FromHost(i, &k, &q); h[i] = to[i] = DefaultOf(k, q); } h[HostIndex(0, FILTER_DRY)] = .3f; h[HostIndex(0, SOUND_LEVEL)] = .2f; std::string text = WriteSound(h.data(), 0); const bool read = ReadSound(text, 3, to.data()) && to[HostIndex(3, FILTER_DRY)] == .3f && to[HostIndex(3, SOUND_LEVEL)] == .2f;
    const size_t at = text.find("FILTER_DRY"); if (at != std::string::npos) text.erase(at, text.find('\n', at) + 1 - at); Check("a SOUND keeps it, and one from before has it at 0", read && at != std::string::npos && ReadSound(text, 3, to.data()) && to[HostIndex(3, FILTER_DRY)] == 0); }
  printf("%s\n", fails ? "FAILED" : "all good"); return fails;
}
