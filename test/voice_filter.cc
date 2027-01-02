// CLIMB and MOUTH, the filter in front of DRIVE: what they do, that no setting is a bad one, and that they are not there when they are off.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "core/voice_filter.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-78s %8.3f %8.3f %s\n", what, a, b, ok ? "" : "FAIL"); fails += !ok; }
typedef std::vector<float> Sound;
static uint32_t dice = 7;
static float Noise() { dice = dice * 1664525u + 1013904223u; return float(int32_t(dice)) / 2147483648.0f; }
enum { SAW, NOISE, SINE, LOUD };
static Sound Make(int kind, double hz, double seconds) { Sound x(size_t(seconds * 4000) * kBlock); double p = 0; for (float& v : x) { p += hz / kRate; p -= floor(p); v = kind == NOISE ? .4f * Noise() : kind == SINE ? .5f * float(sin(2 * M_PI * p)) : (kind == LOUD ? 1.6f : .4f) * float(2 * p - 1); } return x; }
static Sound Through(Sound x, int type, float amount, float move, int voice = 5, float phase = 0) { VoiceFilter f; f.Init(voice); for (size_t i = 0; i < x.size(); i += kBlock) { f.Process(&x[i], type, amount, move, phase, { i == 0, 1, 110 }, kBlock); if (type == VFX_VIBE) { phase += VibeHz(move) * kBlock / kRate; phase -= floorf(phase); } } return x; }
static double Level(const Sound& y, double from, double to) { double s = 0; for (size_t i = size_t(from * kRate); i < size_t(to * kRate); ++i) s += y[i] * y[i]; return 10 * log10(s / ((to - from) * kRate) + 1e-15); }
static double At(const Sound& y, double hz, double from, int n = 24000) { double c = 0, s = 0; for (int i = 0; i < n; ++i) { const double w = .5 - .5 * cos(2 * M_PI * i / n), v = w * y[size_t(from * kRate) + i]; c += v * cos(2 * M_PI * hz * i / kRate); s += v * sin(2 * M_PI * hz * i / kRate); } return 4 * hypot(c, s) / n; }
// How loud a tone comes through, in dB. Measured with noise: a tone by itself would be made as loud as it was.
static double Passes(float phase, double hz) {
  static const Sound x = Make(NOISE, 0, 6); static Sound y; static float last = -1; if (phase != last) { y = Through(x, VFX_CLIMB, .7f, .5f, 5, phase); last = phase; }
  const int n = 9600; double re = 0, im = 0, all = 0;
  for (size_t at = 24000; at + n < x.size(); at += n / 2) { double a = 0, b = 0, c = 0, d = 0; for (int i = 0; i < n; ++i) { const double w = .5 - .5 * cos(2 * M_PI * i / n), o = 2 * M_PI * hz * i / kRate, co = w * cos(o), si = w * sin(o); a += co * x[at + i]; b += si * x[at + i]; c += co * y[at + i]; d += si * y[at + i]; } re += a * c + b * d; im += b * c - a * d; all += a * a + b * b; }
  return 20 * log10(hypot(re, im) / all);
}

int main() {
  Check("nothing by itself: new sounds and old songs have it OFF", kParams[VFX_TYPE].def == 0 && MissingOf(0, VFX_TYPE) == 0);
  { const Sound x = Make(SAW, 110, .1); Check("  and OFF leaves every sample as it was", Through(x, VFX_OFF, 1, 1) == x && Through(x, 7, 1, 1) == x); }
  const char* const names[] = { "", "CLIMB", "MOUTH", "PHASER", "SPECTRAL LP" };
  for (int type = VFX_CLIMB; type <= VFX_VIBE; ++type) {
    double lo = 99, hi = -99, top = 0, tail = -200, jump = 0; char t[90];
    for (int kind : { SAW, NOISE, SINE, LOUD }) for (double hz : { 41., 110., 440., 1760. }) for (float a : { .1f, .4f, .7f, .85f, 1.f }) for (float m : { 0.f, .25f, .5f, .72f, 1.f }) {
      if (kind == NOISE && hz > 50) continue;
      Sound x = Make(kind, hz, 2.5); const double in = Level(x, .5, 1); for (size_t i = 48000; i < x.size(); ++i) x[i] = 0;
      const Sound y = Through(x, type, a, m); const double l = Level(y, .5, 1) - in;
      if (kind != SINE) { lo = std::min(lo, l); hi = std::max(hi, l); }      // a single tone may fall into a notch
      tail = std::max(tail, Level(y, 2.4, 2.5)); for (float v : y) top = std::max(top, std::isfinite(v) ? double(fabsf(v)) : 1e9);
    }
    snprintf(t, 90, "%s: about as loud at every setting (dB, softest and loudest)", names[type]); Check(t, lo > -4 && hi < 3, lo, hi);
    Check("  no setting explodes (highest peak), and silence follows silence (dB)", top < 6 && tail < -90, top, tail);
    // AMOUNT at 0 is the sound as it came
    const Sound x = Make(SAW, 110, .5), y = Through(x, type, 0, .5f); double off = 0; for (size_t i = 0; i < x.size(); ++i) off = std::max(off, double(fabsf(x[i] - y[i]))); Check("  AMOUNT at 0 is the sound as it came", off < 1e-6, off);
    // Turned on, off and over in a tone: no step larger than the tone and the filter make themselves
    for (int to : { int(VFX_OFF), type == VFX_CLIMB ? int(VFX_MOUTH) : int(VFX_CLIMB) }) { Sound s = Make(SINE, 110, 1.2); VoiceFilter f; f.Init(1); size_t i = 0; const int plan[] = { type, to, type, to }; for (; i < s.size(); i += kBlock) f.Process(&s[i], plan[i * 4 / s.size()], .7f, .3f, 0, { false, 1, 110 }, kBlock);
      for (size_t k = 1; k + 1 < s.size(); ++k) jump = std::max(jump, double(fabsf(s[k + 1] - 2 * s[k] + s[k - 1]))); }
    Check("  switching in a held tone does not click (sharpest bend)", jump < .004, jump);
  }
  // CLIMB: notches, and they move as fast and where MOVE says
  { double lo = 99, hi = -99; for (double f = 100; f < 6000; f *= 1.03) { const double d = Passes(0, f); lo = std::min(lo, d); hi = std::max(hi, d); } Check("CLIMB cuts notches (dB, deepest and highest)", lo < -12 && hi < 9, lo, hi);
    Check("  MOVE: the middle stands still, the ends make four rounds a second", ClimbHz(.5f) == 0 && fabs(ClimbHz(1) - 3.99) < .05 && ClimbHz(0) == -ClimbHz(1), ClimbHz(.7f), ClimbHz(1));
    const auto Notch = [](float phase, double from, double to) { double best = 99, at = 0; for (double f = from; f < to; f *= 1.01) { const double d = Passes(phase, f); if (d < best) { best = d; at = f; } } return at; };
    const double n0 = Notch(0, 500, 1300), n1 = Notch(.1f, n0 * .97, n0 * 1.35); Check("  the place in the part decides where: a little later the notch is higher (Hz)", n1 > n0 * 1.01 && n1 < n0 * 1.3, n0, n1); }
  // UNI-VIBE: notches that the lamp moves, and the rate it says
  { static const Sound x = Make(NOISE, 0, 6); double at[2] = { 0, 0 }, deep[2]; for (int k = 0; k < 2; ++k) { Sound y = x; VoiceFilter f; f.Init(5); for (size_t i = 0; i < y.size(); i += kBlock) f.Process(&y[i], VFX_VIBE, .7f, .5f, k ? .25f : .75f, { false, 1, 110 }, kBlock);
      deep[k] = 99; for (double hz = k ? 4 * at[0] : 50; hz < (k ? 9 * at[0] : 250); hz *= 1.02) { double re = 0, im = 0, all = 0; const int n = 9600; for (size_t o = 24000; o + n < x.size(); o += n) { double a = 0, b = 0, c = 0, d = 0; for (int i = 0; i < n; ++i) { const double w = .5 - .5 * cos(2 * M_PI * i / n), q = 2 * M_PI * hz * i / kRate, co = w * cos(q), si = w * sin(q); a += co * x[o + i]; b += si * x[o + i]; c += co * y[o + i]; d += si * y[o + i]; } re += a * c + b * d; im += b * c - a * d; all += a * a + b * b; } const double v = 20 * log10(hypot(re, im) / all); if (v < deep[k]) { deep[k] = v; at[k] = hz; } } }
    Check("eight-stage phaser: lowest notch (dB, lamp dark and lit)", deep[0] < -9 && deep[1] < -9, deep[0], deep[1]); Check("  and the lamp moves it by 2.6 octaves (Hz)", fabs(log2(at[1] / at[0]) - 2.6) < .15, at[0], at[1]); Check("  RATE from .05 to 6 Hz", fabs(VibeHz(0) - .05) < 1e-4 && fabs(VibeHz(1) - 6) < .01, VibeHz(0), VibeHz(1)); }
  // MOUTH: the first two resonances of "a" and "i"
  { const Sound x = Make(NOISE, 0, 9); const auto Best = [&](float move, double from, double to) { const Sound y = Through(x, VFX_MOUTH, 1, move, 5); double best = 0, at = 0; for (double f = from; f < to; f *= 1.02) { double s = 0; for (int k = 0; k < 40; ++k) s += pow(At(y, f, .5 + .2 * k, 4800), 2); if (s > best) { best = s; at = f; } } return at; };
    const double a = Best(.5f, 400, 900), i = Best(1, 1400, 2700), i1 = Best(1, 180, 500); Check("MOUTH: the first resonance of A and the second of I (Hz)", fabs(a / 700 - 1) < .12 && fabs(i / 2190 - 1) < .1, a, i); Check("  the first of I", fabs(i1 / 258 - 1) < .2, i1);
    const Sound u = Through(x, VFX_MOUTH, 1, .5f, 0), w = Through(x, VFX_MOUTH, 1, .5f, 3); Check("  every voice has its own throat", u != w); }
  // SPECTRAL LP
  { const Sound x = Make(NOISE, 0, 4); const Sound y = Through(x, VFX_SPECTRAL, 0, 1); double off = 0; for (size_t i = 4800; i < x.size(); ++i) off = std::max(off, double(fabsf(y[i] - x[i - 39]))); Check("SPECTRAL LP: with AM at 0 and CUTOFF at the end it is the sound as it came, 39 samples later", off < 2e-5, off);
    const auto Db = [&](float move, double hz) { const Sound s = Make(SINE, hz, 1); return 20 * log10(At(Through(s, VFX_SPECTRAL, 0, move), hz, .4) / At(s, hz, .4) + 1e-9); };
    const double c = SpectralHz(.6f); Check("  an octave above CUTOFF and two below it (dB)", Db(.6f, 2 * c) < -40 && fabs(Db(.6f, c / 4)) < 1.5, Db(.6f, 2 * c), Db(.6f, c / 4));
    Check("  CUTOFF is where the knob says: 40 Hz to 20 kHz", fabs(SpectralHz(0) - 40) < .1 && fabs(SpectralHz(1) - 20000) < 20, SpectralHz(0), SpectralHz(1));
    double lo = 99, hi = -99, top = 0, tail = -200; for (int kind : { SAW, SINE, NOISE, LOUD }) for (double hz : { 41., 440., 1760. }) for (float a : { 0.f, .5f, 1.f }) for (float m : { 0.f, .4f, .72f, .97f, 1.f }) { Sound s = Make(kind, hz, 2.5); for (size_t i = 48000; i < s.size(); ++i) s[i] = 0; const double in = Level(s, .5, 1); const Sound z = Through(s, VFX_SPECTRAL, a, m); hi = std::max(hi, Level(z, .5, 1) - in); tail = std::max(tail, Level(z, 2.4, 2.5)); for (float v : z) top = std::max(top, std::isfinite(v) ? double(fabsf(v)) : 1e9); }
    Check("  no setting explodes (highest peak), and silence follows silence (dB)", top < 6 && tail < -90, top, tail); Check("  it is never much louder than what came in (dB)", hi < 4, hi);
    const Sound w = Through(x, VFX_SPECTRAL, 1, 1); lo = 99; hi = -99; for (double f = 60; f < 15000; f *= 1.12) { double a = 0, b = 0; for (int k = 0; k < 8; ++k) { a += pow(At(w, f, 1 + .02 * k, 4800), 2); b += pow(At(x, f, 1 + .02 * k, 4800), 2); } const double d = 10 * log10(a / b); lo = std::min(lo, d); hi = std::max(hi, d); } Check("  AM at full depth: the loudest and softest band at one moment (dB)", lo < -12 && hi > 3, lo, hi);
    double jump = 0; for (int to : { int(VFX_OFF), int(VFX_CLIMB), int(VFX_MOUTH) }) { Sound s = Make(SINE, 110, 1.2); VoiceFilter f; f.Init(1); size_t i = 0; const int plan[] = { VFX_SPECTRAL, to, VFX_SPECTRAL, to }; for (; i < s.size(); i += kBlock) f.Process(&s[i], plan[i * 4 / s.size()], .7f, .6f, 0, { false, 1, 110 }, kBlock); for (size_t k = 1; k + 1 < s.size(); ++k) jump = std::max(jump, double(fabsf(s[k + 1] - 2 * s[k] + s[k - 1]))); } Check("  switching in a held tone does not click (sharpest bend)", jump < .004, jump); }
  // In the vactrol mode it ends with the note, and it is heard in every voice
  for (int type = VFX_OFF; type < kNumVoiceFilters; ++type) for (int mode : { int(VACTROL_BOTH), int(VACTROL_VOLUME), int(VACTROL_FILTER) }) {
    std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[AMP_TYPE] = 1; p[AMP_VACTROL] = mode; p[AMP_MEMORY] = 0; p[AMP_RESPONSE] = .3f; p[VFX_TYPE] = type; p[VFX_AMOUNT] = 1; p[ENV1_TIME3] = 1; p[ENV1_TIME4] = .2f; p[FX_REVERB] = 0; p[AMP_FX] = 0;
    float l[kBlock], r[kBlock]; Sound y; const uint8_t on[3] = { 0x90, 48, 110 }, off[3] = { 0x80, 48, 0 }; e->Midi(on, 3); for (int i = 0; i < 16000; ++i) { if (i == 4000) e->Midi(off, 3); e->Render(l, r); y.insert(y.end(), l, l + kBlock); }
    static double plain; const double sounds = Level(y, .3, 1), after = Level(y, 3, 3.5); if (!type) plain = after; char t[90]; snprintf(t, 90, "vactrol mode %d, %s: sounds, and is gone two seconds after the note", mode, type ? names[type] : "OFF"); Check(t, sounds > -45 && after < std::max(-70., plain + 6), sounds, after); }
  // parameters, sounds, modulation
  { bool there = true; for (int k = 0; k < kNumParts; ++k) for (int q = VFX_TYPE; q < FRAME; ++q) { int a, b; FromHost(HostIndex(k, q), &a, &b); there &= a == k && b == q && IsPartParam(q) && IsLockable(q); } Check("every part has its own, after the voices in all", there && HostIndex(7, VFX_MOVE) == kFrameAt - 1);
    Sound h(kNumHost), to(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, q; FromHost(i, &k, &q); h[i] = to[i] = DefaultOf(k, q); }
    h[HostIndex(0, VFX_TYPE)] = VFX_MOUTH; h[HostIndex(0, VFX_MOVE)] = .2f; std::string text = WriteSound(h.data(), 0); const bool read = ReadSound(text, 3, to.data()) && to[HostIndex(3, VFX_TYPE)] == VFX_MOUTH && to[HostIndex(3, VFX_MOVE)] == .2f;
    const size_t at = text.find("VFX_TYPE"); if (at != std::string::npos) text.erase(at, text.find('\n', at) + 1 - at); Check("a SOUND keeps it, and one from before has it OFF", read && at != std::string::npos && ReadSound(text, 3, to.data()) && to[HostIndex(3, VFX_TYPE)] == 0);
    int a = 0, m = 0; for (int i = 0; i < kNumDestinations; ++i) { if (kDestinations[i].param == VFX_AMOUNT) a = i; if (kDestinations[i].param == VFX_MOVE) m = i; }
    Sound y[3]; for (int k = 0; k < 3; ++k) { std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[VFX_TYPE] = VFX_MOUTH; p[VFX_MOVE] = .2f; if (k) { p[SLOT1_SRC] = SRC_LFO1; p[SLOT1_DST] = float(k == 1 ? a : m); p[SLOT1_AMT] = .5f; } float l[kBlock], r[kBlock]; const uint8_t on[3] = { 0x90, 48, 110 }; e->Midi(on, 3); for (int i = 0; i < 4000; ++i) { e->Render(l, r); y[k].insert(y[k].end(), l, l + kBlock); } }
    Check("AMOUNT and MOVE can be modulated", a && m && y[0] != y[1] && y[0] != y[2] && y[1] != y[2], a, m); }
  for (int type = VFX_CLIMB; type < kNumVoiceFilters; ++type) { Sound x = Make(SAW, 110, 20); const auto t0 = std::chrono::steady_clock::now(); x = Through(x, type, .7f, .72f); const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf("%s: 16 voices take %.2f %% of one core of this computer\n", names[type], 1600 * s / 20); }
  printf("%s\n", fails ? "FAILED" : "all good"); return fails;
}
