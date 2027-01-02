// MODELS: CLEAN against ORIGINAL. The same sound with fewer false tones, old songs as they were, and no clicks on the way.
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include "core/banks.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "stmlib/utils/random.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-100s %8.2f %8.2f %s\n", what, a, b, ok ? "" : "WRONG"); fails += !ok; }
struct Rig {
  std::unique_ptr<Engine> e{new Engine}; float* p; std::vector<float> out;
  explicit Rig(bool clean) { static const WaveSet w = ReadyBanks(); stmlib::Random::Seed(7); e->SetWaves(&w); p = e->params(0); p[OSC_MODELS] = clean;
    const float set[][2] = { { OSC_A_DRIFT, 0 }, { OSC_B_DRIFT, 0 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { AMP_FX, 0 }, { AMP_SPREAD, 0 }, { VOICE_MODE, 2 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { MUL_A, .7f }, { MUL_B, 0 } };
    for (auto& s : set) p[int(s[0])] = s[1]; }
  void Sine() { p[OSC_B_MODEL] = 2; p[OSC_B_TIMBRE] = 0; }
  void Key(int note, bool on = true) { uint8_t m[3] = { uint8_t(on ? 0x90 : 0x80), uint8_t(note), 100 }; e->Midi(m, 3); }
  void Run(double s) { float a[kBlock], b[kBlock]; for (int i = 0; i < int(s * 4000); ++i) { e->Render(a, b); out.insert(out.end(), a, a + kBlock); } }
  double Level() const { double s = 0; for (float x : out) s += x * x; return 10 * log10(s / out.size() + 1e-12); }
  double Jump() const { double s = 0; for (size_t i = 2; i < out.size(); ++i) s = std::max(s, double(fabsf(out[i] - 2 * out[i - 1] + out[i - 2]))); return s; }
};
// What does not belong to the note, in dB against what does. Windowed, and at a pitch measured from the sound.
static double Rough(const std::vector<float>& x, double hz) {
  const int from = 24000, n = 32768; const double w = 2 * M_PI / 48000;
  const auto at = [&](double f, int first, int len) { std::complex<double> z = 0, t = 1, step = std::polar(1.0, -w * f); for (int i = 0; i < len; ++i, t *= step) { const double u = 2 * M_PI * i / len; z += double(x[from + first + i]) * (.42 - .5 * cos(u) + .08 * cos(2 * u)) * t; } return z; };
  for (int k = 0; k < 3; ++k) { const std::complex<double> a = at(hz, 0, n / 2), b = at(hz, n / 2, n / 2); hz += std::arg(b * std::conj(a) * std::polar(1.0, -w * hz * (n / 2))) / (w * (n / 2)); }
  double all = 0, good = 0;
  for (int i = 0; i < n; ++i) { const double u = 2 * M_PI * i / n, y = x[from + i] * (.42 - .5 * cos(u) + .08 * cos(2 * u)); all += y * y; }
  for (int h = 1; h * hz < 23900; ++h) for (int j = -3; j <= 3; ++j) good += std::norm(at(h * hz + j * 48000.0 / n, 0, n)) * 2 / n;
  return 10 * log10(std::max(all - good, 1e-9 * all) / good);
}

int main() {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  Check("a song that says nothing about MODELS has ORIGINAL, a new one CLEAN", MissingOf(3, OSC_MODELS) == 0 && DefaultOf(3, OSC_MODELS) == 1);
  { std::vector<float> h(kNumHost); LoadSound(3, 2, h.data()); Check("the factory's sounds have CLEAN", h[HostIndex(2, OSC_MODELS)] == 1);
    std::string text = WriteSound(h.data(), 2); const size_t at = text.find("OSC_MODELS"); const bool found = at != std::string::npos; if (found) text.erase(at, text.find('\n', at) + 1 - at);
    Check("a SOUND keeps it, and one from before has ORIGINAL", found && ReadSound(text, 2, h.data()) && h[HostIndex(2, OSC_MODELS)] == 0); }
  // The level of every model. Some differ by chance, since their parts start anywhere.
  for (int m = 0; m < 24; ++m) { double at[2]; for (int c = 0; c < 2; ++c) { Rig r(c); r.p[OSC_A_MODEL] = m; r.Key(45); r.Run(2); at[c] = r.Level(); }
    char t[64]; snprintf(t, sizeof(t), "%s is as loud as before", kModelNames[m]); Check(t, fabs(at[0] - at[1]) < (m >= 9 && m <= 15 ? 6 : 1.5) && at[1] > -60, at[0], at[1]); }
  // False tones.
  { const auto rough = [](bool c, int note, auto set) { Rig r(c); r.Sine(); set(r.p); r.Key(note); r.Run(1.5); return Rough(r.out, 440 * exp2((note - 69) / 12.0)); };
    const auto both = [&](const char* what, int note, double better, auto set) { const double a = rough(false, note, set), b = rough(true, note, set); Check(what, b < a - better, a, b); };
    both("rough tones, dB: waveshaper with TIMBRE moved by a sine an octave up", 69, 12, [](float* p) { p[OSC_A_MODEL] = 1; p[OSC_A_TIMBRE_MOD] = .5f; p[OSC_A_TIMBRE_SRC] = SRC_OSC_B; p[OSC_B_TUNE] = 12; });
    both("  formant with MORPH moved", 69, 12, [](float* p) { p[OSC_A_MODEL] = 3; p[OSC_A_MORPH_MOD] = .5f; p[OSC_A_MORPH_SRC] = SRC_OSC_B; });
    both("  phase distortion, a high note", 81, 8, [](float* p) { p[OSC_A_MODEL] = 17; p[OSC_A_TIMBRE] = .6f; });
    both("  FM of a waveshaper by a sine", 69, 4, [](float* p) { p[OSC_A_MODEL] = 1; p[OSC_A_TIMBRE] = .7f; p[OSC_A_FM] = .4f; p[OSC_A_FM_SRC] = SRC_OSC_B; }); }
  // FM between the two in every direction keeps its colour: as loud, and never wild.
  for (int k = 0; k < 9; ++k) { double at[2]; for (int c = 0; c < 2; ++c) { Rig r(c); r.Sine(); r.p[OSC_A_MODEL] = 2; r.p[OSC_A_TIMBRE] = 0; r.p[MUL_B] = .5f; const int a = k % 3, b = k / 3;
      if (a) { r.p[OSC_A_FM] = .5f; r.p[OSC_A_FM_SRC] = SRC_OSC_A + a - 1; } if (b) { r.p[OSC_B_FM] = .5f; r.p[OSC_B_FM_SRC] = SRC_OSC_A + b - 1; } r.Key(50); r.Run(1.5); at[c] = r.Jump(); }
    char t[96]; static const char* const by[] = { "-", "A", "B" }; snprintf(t, sizeof(t), "FM into A from %s, into B from %s: as sharp as before", by[k % 3], by[k / 3]); Check(t, at[1] < 1.25 * at[0] + 1e-3, at[0] * 100, at[1] * 100); }
  // FM and TIMBRE turned up from nothing while a sine sounds, and down again: no jump.
  for (int way = 0; way < 2; ++way) { Rig r(true); r.Sine(); r.p[OSC_A_MODEL] = 2; r.p[OSC_A_TIMBRE] = 0; r.p[way ? OSC_A_TIMBRE_SRC : OSC_A_FM_SRC] = SRC_OSC_B; r.p[OSC_A_HARMONICS] = .3f;
    r.Key(45); r.Run(.5); r.out.clear(); r.Run(.3); const double still = r.Jump(); r.out.clear();
    for (int i = 0; i < 40; ++i) { r.p[way ? OSC_A_TIMBRE_MOD : OSC_A_FM] = i < 20 ? .03f * (i & 1) : 0; r.Run(.05); }
    Check(way ? "MOD of TIMBRE on and off again and again: no click" : "FM on and off again and again: no click", r.Jump() < 6 * still, still * 1e4, r.Jump() * 1e4); }
  // Everything by dice, with changes of MODELS, WAVES and the models while it plays.
  { double top = 0; bool bad = false; Rig r(true); srand(3);
    for (int i = 0; i < 3000; ++i) {
      for (int q = 0; q < kNumOld; ++q) if (rand() % 12 == 0) { const float u = rand() % 5 ? rand() / float(RAND_MAX) : rand() % 2; r.p[q] = kParams[q].min + u * (TopOf(q) - kParams[q].min); if (IsStepped(kParams[q].kind)) r.p[q] = roundf(r.p[q]); }
      for (int q : { OSC_A_TIMBRE_SRC, OSC_A_MORPH_SRC, OSC_A_FM_SRC, OSC_B_TIMBRE_SRC, OSC_B_MORPH_SRC, OSC_B_FM_SRC }) if (rand() % 2) r.p[q] = SRC_OSC_A + rand() % 2;
      r.p[OSC_MODELS] = rand() % 8 != 0; r.p[OSC_A_WAVES] = rand() % 2; r.p[OSC_B_WAVES] = rand() % 2; if (rand() % 6 == 0) r.p[OSC_A_MODEL] = 5; r.p[VOLUME] = .5f;
      r.Key(24 + rand() % 90, rand() % 3 != 0); r.out.clear(); r.Run(.02); for (float x : r.out) { bad |= !std::isfinite(x); top = std::max(top, double(fabsf(x))); } }
    Check("3000 random settings in a row: no wild numbers", !bad && top > .05 && top <= 1.01, top); }
  { double load[3]; for (int k = 0; k < 3; ++k) { Rig r(k > 0); r.p[VOICE_MODE] = 0; r.p[OSC_A_MODEL] = r.p[OSC_B_MODEL] = 4; if (k == 2) { r.p[OSC_A_TIMBRE_SRC] = r.p[OSC_A_FM_SRC] = SRC_OSC_B; r.p[OSC_B_TIMBRE_SRC] = r.p[OSC_B_FM_SRC] = SRC_OSC_A; r.p[OSC_A_TIMBRE_MOD] = r.p[OSC_B_TIMBRE_MOD] = r.p[OSC_A_FM] = r.p[OSC_B_FM] = .3f; }
      for (int i = 0; i < 16; ++i) r.Key(40 + i); r.Run(.3); const auto t = std::chrono::steady_clock::now(); r.Run(2); load[k] = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / 2 * 100; }
    printf("16 voices, Harmonic twice, percent of one core: original %.0f, clean %.0f, clean with FM and TIMBRE both ways %.0f\n", load[0], load[1], load[2]); }
  printf(fails ? "%d WRONG\n" : "all good\n", fails);
  return fails != 0;
}
