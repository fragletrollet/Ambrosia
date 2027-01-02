// The effects behind TYPE: switching, and the knobs, SEED and FREEZE of ODDCOAST.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "core/effects.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "core/zeroed.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-76s %8.2f %8.2f %s\n", what, a, b, ok ? "" : "FAIL"); fails += !ok; }
struct Fx {
  Zeroed<Effects> e_; Effects& e; float p[NUM_PARAMS]; double t = 0; double last[2] = { 0, 0 };
  Fx() : e_(1), e(e_[0]) { for (int i = 0; i < NUM_PARAMS; ++i) p[i] = kParams[i].def; e.Init(); p[FX_TYPE] = FX_ODDCOAST; p[FX_DRYWET] = 1; }
  double hz = 500, level = .1, peak = 0, jump = 0;
  std::vector<float> out;
  double Run(double seconds) {                        // decibels
    out.clear(); double s = 0; peak = jump = 0; const int n = int(seconds * 4000);
    for (int i = 0; i < n; ++i) {
      float l[12], r[12]; for (int k = 0; k < 12; ++k, t += 1 / 48000.0) l[k] = r[k] = float(level * sin(2 * M_PI * hz * t));
      e.Process(p, -1, l, r, 12);
      for (int k = 0; k < 12; ++k) { if (!std::isfinite(l[k]) || !std::isfinite(r[k])) { printf("NOT FINITE\n"); ++fails; return 99; } s += l[k] * l[k] + r[k] * r[k]; peak = std::max(peak, double(std::max(fabsf(l[k]), fabsf(r[k])))); jump = std::max(jump, fabs(l[k] - last[0])); last[0] = l[k]; out.push_back(l[k]); }
    }
    return 10 * log10(s / (n * 24.0) + 1e-15);
  }
  double Hz() const { int n = 0; size_t a = 0, b = 0; for (size_t i = 1; i < out.size(); ++i) if (out[i - 1] < 0 && out[i] >= 0) { if (!n++) a = i; b = i; } return n > 1 ? (n - 1) * 48000.0 / (b - a) : 0; }
};
// One of the rooms, or MIST. effects 11 to effects 19 run only this, for VOID to SILT.
static void Room(int k) {
  float d[NUM_PARAMS]; for (int i = 0; i < NUM_PARAMS; ++i) d[i] = kParams[i].def;
    const bool shifts = k >= FX_DAWN && k <= FX_WILT, mist = k == FX_MIST, silt = k == FX_SILT;
    const auto Start = [&](double level, double hz) { Fx* f = new Fx; f->p[FX_PROGRAM] = float(k); f->level = 0; f->Run(.05); f->level = level; f->hz = hz; return std::unique_ptr<Fx>(f); };
    char name[32]; FormatParam(FX_PROGRAM, float(k), name, 32); char t[100];
    { auto f = Start(.1, 500); f->Run(3); const double on = f->Run(1); f->level = 0; f->Run(.4); const double a = f->Run(silt ? 2.24 : .5), b = (f->Run(silt ? 2.24 : 1), f->Run(silt ? 2.24 : .5)), s = silt ? silt::DecaySeconds(d) : mist ? mist::DecaySeconds(d) : k >= FX_VELVET ? lush::DecaySeconds(d, k - FX_VELVET) : space::DecaySeconds(d, k - FX_VOID), want = (silt ? 4.48 : 1.5) * 60 / s;
      snprintf(t, 100, "%s: rings as long as it says", name); Check(t, on > -50 && on < -15 && (a - b) > (shifts ? .25 : .6) * want && (a - b) < (shifts ? 2.5 : 1.5) * want, a - b, want); }
    { auto f = Start(.1, 500); f->Run(3); f->p[FX_FREEZE] = 1; f->Run(.5); f->level = 0; f->Run(2); const double a = f->Run(2); f->Run(60); const double b = f->Run(2); f->p[FX_SEED] = 1; f->Run(.02); const double c = f->Run(.5); Check("  FREEZE: for ever. SEED empties it, without a click", fabs(a - b) < (k >= FX_VELVET ? 2 : 1) && c < -110 && f->jump < .02, a - b, c); }
    if (silt) { double worst = -99; for (float q : { 0.f, .1f, .4f, .7f, 1.f }) for (double hz : { 110., 400. }) { auto f = Start(.1, hz); f->p[FX_REVERB] = 1; f->p[FX_FEEDBACK] = 1; f->p[FX_SIZE] = q; f->Run(4); f->level = 0; f->Run(3); const double a = f->Run(4); f->Run(12); worst = std::max(worst, f->Run(4) - a); }
      Check("  the longest setting never builds up by itself", worst < 0, worst); }
    { double v[3]; for (int i = 0; i < 3; ++i) { auto f = Start(.1, 6000); f->p[FX_FEEDBACK] = i == 0 ? 0 : i == 1 ? .2f : 1; f->Run(2); f->level = 0; f->Run(silt ? 3 : 1); v[i] = f->Run(.5); } Check("  FEEDBACK is how long the treble lives", v[0] < v[1] - 6 && v[1] < v[2], v[1] - v[0], v[2] - v[1]); }
    { auto f = Start(.1, 200); f->Run(2); double most = 0; for (float q : { 0.f, 1.f, .3f, .7f }) { f->p[FX_SIZE] = q; f->p[FX_TIME] = q; f->Run(.7); most = std::max(most, f->jump / f->peak); } Check("  SIZE and TIME glide, without clicks", most < .1, most); }
    { auto f = Start(.1, 500); f->p[FX_PROGRAM] = float(k == FX_SILT ? FX_VOID : k + 1); f->Run(.05); const double j = f->jump; f->p[FX_PROGRAM] = float(k); f->level = 0; f->Run(.05); f->Run(.05); const double a = f->Run(2); Check("  another program fades, and the next one starts empty", j < .05 && a < -100, j, a); }
    { auto f = Start(.5, 100); unsigned s = 3; auto R = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / float(1 << 24); }; double top = 0;
      for (int i = 0; i < 800; ++i) { for (int q = FX_DENSITY; q < EQ_ON; ++q) if (R() < .3f) { const float v = R(); f->p[q] = kParams[q].min + (v < .1f ? 0 : v > .9f ? 1 : R()) * (kParams[q].max - kParams[q].min); } f->hz = 50 * exp2f(R() * 8); f->Run(.02); top = std::max(top, f->peak); }
      Check("  800 random settings in a row: no wild numbers", top < 3, top); }
}
int main(int argc, char** argv) {
  if (argc > 1 && atoi(argv[1]) > 10) { Room(atoi(argv[1]) - 10); puts(fails ? "FAILED" : "all good"); return fails; }
  // WORN: RECORD, JUNK, BENT and TAPE
  for (int g = 0; g < worn::ECHOES; ++g) if (argc < 2 || atoi(argv[1]) == g) for (int k = 0; k < worn::Kinds(g); ++k) {
    const auto Old = [&](double level, double hz) { Fx* f = new Fx; f->p[FX_TYPE] = FX_WORN; f->p[FX_PROGRAM] = float(g); f->p[FX_QUALITY] = float(k); f->level = level; f->hz = hz; f->Run(.05); return std::unique_ptr<Fx>(f); };
    char t[120]; snprintf(t, 120, "%s, %s: about as loud as what comes in", worn::kGroupNames[g], worn::kKindNames[g][k]);
    { auto f = Old(.1, 500); f->Run(1); const double a = f->Run(3) + 20; Check(t, a > -6 && a < (g == 4 ? 11 : 6), a, f->peak);      // JUNK is evened out with music, and 500 Hz is in the middle of a telephone
     
      f->level = 0; f->Run(g == 3 && k == 3 ? 90 : 20); const double b = f->Run(1); Check("  silent after a while, hiss too", b < (g == 3 ? -60 : -95), b); }
    { auto f = Old(.1, 500); f->Run(2); f->p[FX_FREEZE] = 1; f->Run(1); f->level = 0; f->Run(3); const double a = f->Run(4); f->Run(20); const double b = f->Run(4); Check("  FREEZE goes on for ever", a > -45 && fabs(a - b) < 2.5, a, b); }
    { auto f = Old(.1, 500); f->p[FX_DENSITY] = f->p[FX_FEEDBACK] = 0; f->p[FX_TIME_RND] = -1; f->Run(2); f->p[FX_SEED] = 1; f->Run(.01); const double a = f->jump; f->Run(2); const double b = f->Run(.3), c = f->Hz(); f->p[FX_SEED] = 0; f->Run(3); const double e = f->Run(.5);
      Check(worn::Turns(g) ? "  SEED stops it, and it runs again" : g == 4 && k == 2 ? "  SEED: the mobile calls, over the music" : g == 1 || g == 4 ? "  SEED repeats, and lets go" : g == 2 ? "  SEED dives, and comes back" : k == 3 ? "  SEED wipes the loop" : "  SEED stops the reels, and they run again", (worn::Turns(g) ? b < -70 : g == 1 || g == 4 ? b > -35 : g == 2 ? c < 320 : k == 3 ? b > -32 : b < -60) && e > -32, g == 2 ? c : b, e); Check("  SEED: no jump", a < .06, a); }
    { auto f = Old(.1, 500); f->p[FX_TIME] = f->p[FX_DENSITY] = f->p[FX_REVERB] = 0; f->p[FX_PITCH] = -12; f->Run(1); f->Run(.3); const double a = f->Hz(); Check("  PITCH an octave down", g == 2 && k == 1 ? fabs(a - 210) < 14 : fabs(a - 250) < 16, a); }
    { auto f = Old(.1, 500); if (g >= 4) f->p[FX_DENSITY] = 0; f->p[FX_QUALITY] = float((k + 1) % worn::Kinds(g)); f->Run(.1); const double a = f->jump; f->p[FX_PROGRAM] = float((g + 1) % worn::kNumGroups); f->Run(.1); Check("  another kind, another group: no jump", a < .07 && f->jump < .07, a, f->jump); }
  }
  // ECHO. SHIFT, TUNED and CROWD: effects 6 runs only these, and the knobs at random
  if (argc < 2 || atoi(argv[1]) == worn::ECHOES) for (int k = 0; k < worn::kNumEchoes; ++k) {
    const auto Echo = [&](double level, double hz) { Fx* f = new Fx; f->p[FX_TYPE] = FX_WORN; f->p[FX_PROGRAM] = worn::ECHOES; f->p[FX_QUALITY] = float(k); f->p[FX_TIME] = k == worn::ECHO_TUNED ? .05f : .57f; f->level = 0; f->hz = hz; f->Run(.05); f->e.Tempo(120); f->e.Heard(69); f->Run(.05); f->level = level; return std::unique_ptr<Fx>(f); };
    const bool tuned = k == worn::ECHO_TUNED; const double hz = tuned ? 440 : 500; char t[120]; snprintf(t, 120, "ECHO, %s: about as loud as what comes in", worn::kKindNames[worn::ECHOES][k]);
    { auto f = Echo(.1, hz); f->Run(2); const double a = f->Run(2) + 20; Check(t, a > -9 && a < 9, a, f->peak); f->level = 0; f->Run(20); const double b = f->Run(1); Check("  silent after a while", b < -95, b); }
    { auto f = Echo(.1, hz); f->Run(2); f->p[FX_FREEZE] = 1; f->Run(1); f->level = 0; f->Run(3); const double a = f->Run(4); f->Run(20); const double b = f->Run(4); Check("  FREEZE goes on for ever", a > -45 && fabs(a - b) < 2.5, a, b); }
    { auto f = Echo(.1, hz); f->Run(2); f->p[FX_SEED] = 1; f->Run(6); f->level = 0; f->Run(4); const double a = f->Run(4), top = f->peak; f->p[FX_SEED] = 0; f->Run(20); const double b = f->Run(1); Check("  SEED runs away, not too loud, and calms down", a > -30 && top < 1.2 && b < -60, a, b); }
    { auto f = Echo(.1, hz); f->p[FX_FEEDBACK] = 1; f->Run(8); f->level = 0; f->Run(8); const double a = f->Run(3); Check("  FEEDBACK fully right goes on by itself, and stays below 1", a > -30 && f->peak < 1.2, a, f->peak); }
    { auto f = Echo(.1, hz); f->Run(1); double most = 0; for (float q : { 0.f, 1.f, .3f, .7f }) { f->p[FX_SIZE] = f->p[FX_SHAPE] = f->p[FX_TIME] = q; f->p[FX_DENSITY] = tuned ? .6f * q : q; f->Run(.5); most = std::max(most, f->jump / std::max(f->peak, .1)); } Check("  the knobs glide, without clicks", most < (tuned ? .5 : .25), most); }
    { auto f = Echo(.1, hz); f->p[FX_QUALITY] = float((k + 1) % 3); f->Run(.1); const double a = f->jump; f->p[FX_PROGRAM] = worn::REELS; f->Run(.1); Check("  another kind, another group: no jump", a < .07 && f->jump < .07, a, f->jump); }
    if (k == worn::ECHO_SHIFT) {
      for (int at : { -19, -7, 7, 19 }) { auto f = Echo(.1, 800); f->p[FX_FEEDBACK] = f->p[FX_REVERB] = f->p[FX_DENSITY] = 0; f->p[FX_SHAPE_RND] = 1; f->p[FX_TIME] = 0; f->p[FX_PITCH] = float(at); f->Run(8); f->Run(2); const double a = f->Hz(), to = 800 + worn::EchoHz(f->p); Check("  PITCH adds its Hz", fabs(a - to) < .15, a, to); }
      Check("  PITCH in the middle is none at all, and the ends are 1000 Hz", worn::EchoHz(Echo(0, 1)->p) == 0 && [&] { auto f = Echo(0, 1); f->p[FX_PITCH] = -24; return worn::EchoHz(f->p); }() == -1000);
      auto f = Echo(.3, 1000); f->p[FX_FEEDBACK] = f->p[FX_REVERB] = 0; f->Run(3); f->level = 0; f->Run(4); f->level = .3; f->out.clear(); f->Run(.3); double early = 0, late = 0; f->Run(.3); for (size_t i = 0; i < f->out.size(); ++i) { const double s = i / 48000.0; (s < .07 ? early : late) = std::max(s < .07 ? early : late, double(fabsf(f->out[i]))); }
      Check("  TIME is on the beat: 1/8 dotted at 120 is 0.375 s", fabs(worn::EchoSeconds(f->p, 120) - .375) < 1e-4 && early < .01 && late > .1, early, late);
    }
    if (tuned) for (float note : { 40.f, 57.f, 76.f }) { auto f = Echo(.0, 1); f->e.Heard(note); f->Run(.1); f->p[FX_FEEDBACK] = .8f; f->p[FX_REVERB] = 0; f->hz = 440 * exp2((note - 69) / 12.0); f->level = .1; f->Run(3); f->level = 0; f->Run(.3); f->Run(2);
      double best = 0, at = 0; for (double c = -20; c <= 20; c += .25) { double a = 0, b = 0; const size_t n = f->out.size(); for (size_t i = 0; i < n; i += 4) { const double h = (.5 - .5 * cos(2 * M_PI * i / n)) * f->out[i], q = 2 * M_PI * f->hz * exp2(c / 1200) * i / 48000; a += h * cos(q); b += h * sin(q); } if (a * a + b * b > best) best = a * a + b * b, at = c; }
      Check("  the strings ring at the note that is played, in cents", best > 0 && fabs(at) < 1, at, note); }
  }
  { double top = 0; unsigned s = 5; const auto R = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / float(1 << 24); }; Fx f; f.p[FX_TYPE] = FX_WORN; f.level = .8;
    for (int i = 0; i < 240; ++i) { for (int q = FX_DENSITY; q <= FX_PITCH_RND; ++q) if (R() < .5f) { const float x = R() < .2f ? 0 : R() < .2f ? 1 : R(); f.p[q] = kParams[q].min + (kParams[q].max - kParams[q].min) * x; } f.p[FX_PROGRAM] = float(int(R() * 32)); f.hz = 40 + 9000 * R() * R(); f.level = R() < .3f ? 0 : R(); f.Run(.15); top = std::max(top, f.peak); }
    Check("WORN: knobs turned at random do no harm", top < 2.5, top); }
  { std::unique_ptr<Engine> e(new Engine); bool ok = true; for (int i = 0; i < worn::kNumShown; ++i) { e->Set(HostIndex(0, FX_PROGRAM), float(worn::kShown[i])); ok &= e->Get(HostIndex(0, FX_PROGRAM)) == worn::kShown[i] && TopOf(FX_PROGRAM) >= worn::kShown[i]; } Check("  every group can be chosen, and the steps of older songs keep their place", ok && LockTop(FX_PROGRAM) == 3); }
  if (argc > 1) { puts(fails ? "FAILED" : "all good"); return fails; }      // effects 3: only the fourth group of WORN; 4 and 5 are what TYPE calls JUNK and RECORD
  float d[NUM_PARAMS]; for (int i = 0; i < NUM_PARAMS; ++i) d[i] = kParams[i].def;
  Check("TYPE: the first one is GRAINS, and what says nothing about it means GRAINS", d[FX_TYPE] == FX_GRAINS && MissingOf(0, FX_TYPE) == FX_GRAINS && MissingOf(0, FX_PROGRAM) == FX_REWIND);
  Check("knobs at their defaults: the pieces of 0.50 and 1.26 s, 25 s of reverb, as it was", fabsf(rewind::PieceSeconds(d, 0) - .497f) < .001f && fabsf(rewind::PieceSeconds(d, 1) - 1.255f) < .001f && fabsf(rewind::DecaySeconds(d) - 25) < .1f && fabsf(rewind::Bright(d)) < .001f && fabsf(rewind::EdgeSeconds(d, 0) - .016f) < 1e-4f && rewind::LagSeconds(d) == 0, rewind::PieceSeconds(d, 0), rewind::DecaySeconds(d));
  { Fx f; f.Run(5); f.p[FX_TYPE] = FX_GRAINS; const double at = (f.Run(.05), f.jump); f.p[FX_TYPE] = FX_ODDCOAST; f.Run(.05); Check("another TYPE fades, without a click", at < .03 && f.jump < .03, at, f.jump);
    f.p[FX_PROGRAM] = 31; f.p[FX_TYPE] = 4; f.Run(1); Check("  a type and a program of a later version do no harm", true); }
  { Fx f; f.p[FX_DENSITY] = 1; f.Run(4); f.level = 0; f.p[FX_TYPE] = FX_GRAINS; f.Run(.5); f.p[FX_TYPE] = FX_ODDCOAST; f.Run(.05); const double a = f.Run(3); Check("  and the next time ODDCOAST starts empty", a < -100, a); }
  { Fx f; f.p[FX_DENSITY] = 1; f.p[FX_PITCH_RND] = -1; f.Run(4); f.Run(.4); const double a = f.Hz(); f.p[FX_PITCH] = 12; f.Run(2); f.Run(.2); Check("PITCH moves the backwards voices by semitones", fabs(a - 500) < 3 && fabs(f.Hz() - 1000) < 8, a, f.Hz()); }
  { Fx f; f.p[FX_DENSITY] = 0; f.p[FX_PITCH] = 12; f.Run(4); f.Run(.5); Check("DENSITY fully left: only the reverb, with its own pitch", fabs(f.Hz() - 500) < 3, f.Hz()); }
  { Fx a, b; a.p[FX_REVERB] = 0; b.p[FX_REVERB] = .4f; for (Fx* f : { &a, &b }) { f->p[FX_DENSITY] = 0; f->Run(3); f->level = 0; f->Run(2); } const double x = a.Run(1), y = b.Run(1); Check("REVERB is how long it rings", x < -120 && y > -60, x, y); }
  { double v[3]; for (int i = 0; i < 3; ++i) { Fx f; f.hz = 8000; f.p[FX_DENSITY] = 0; f.p[FX_FEEDBACK] = i == 0 ? 0 : i == 1 ? .2f : 1; f.Run(2); f.level = 0; f.Run(1); v[i] = f.Run(1); } Check("FEEDBACK is how long the treble lives", v[0] < v[1] - 6 && v[1] < v[2] - 6, v[1] - v[0], v[2] - v[1]); }
  { Fx f; f.p[FX_DENSITY] = 1; f.Run(5); const double before = f.Run(2); f.p[FX_FREEZE] = 1; f.Run(.1); f.level = 0; f.Run(20); const double held = f.Run(2); f.p[FX_REVERB] = 0; f.p[FX_FREEZE] = 0; f.Run(6); const double after = f.Run(1);
    Check("FREEZE holds the moment for as long as it is on", fabs(held - before) < 4 && after < -100, held - before, after); }
  { Fx a, b; for (Fx* f : { &a, &b }) { f->p[FX_DENSITY] = 1; f->Run(3.1); } b.p[FX_SEED] = 1; a.Run(.1); b.Run(.1); double x = 0; for (size_t i = 0; i < a.out.size(); ++i) x = std::max(x, double(fabsf(a.out[i] - b.out[i]))); Check("SEED starts a new piece at once, without a click", x > .01 && b.jump < .02, x, b.jump); }
  { Fx f; unsigned s = 1; auto R = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / float(1 << 24); }; double top = 0; f.level = .5;
    for (int i = 0; i < 1500; ++i) { for (int q = FX_DENSITY; q < EQ_ON; ++q) if (R() < .3f) { const float v = R(); f.p[q] = kParams[q].min + (v < .1f ? 0 : v > .9f ? 1 : R()) * (kParams[q].max - kParams[q].min); } if (i % 50 == 49) f.p[FX_TYPE] = float(int(R() * 2)); f.hz = 50 * exp2f(R() * 8); f.Run(.02); top = std::max(top, f.peak); }
    Check("1500 random settings in a row: no wild numbers", top < 3, top); }
  { std::unique_ptr<Engine> e(new Engine); float* p = e->params(0); p[FX_TYPE] = FX_ODDCOAST; p[FX_PROGRAM] = FX_REWIND; p[FX_SIZE] = .3f; std::vector<float> h(kNumHost), to(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, q; FromHost(i, &k, &q); to[i] = DefaultOf(k, q); h[i] = e->Get(i); }
    std::string text = WriteSound(h.data(), 0); const bool read = ReadSound(text, 0, to.data()) && to[HostIndex(0, FX_TYPE)] == FX_ODDCOAST && to[HostIndex(0, FX_SIZE)] == .3f;
    const size_t at = text.find("FX_TYPE"); const bool found = at != std::string::npos; if (found) text.erase(at, text.find('\n', at) + 1 - at);
    Check("a SOUND keeps the type, and one from before has GRAINS", read && found && ReadSound(text, 0, to.data()) && to[HostIndex(0, FX_TYPE)] == FX_GRAINS); }
  for (int k = FX_VOID; k <= FX_SILT; ++k) Room(k);
  for (int k = FX_DAWN; k <= FX_WILT; ++k) { double least = 99; for (int at = -24; at <= 24; at += 4) { Fx f; f.p[FX_PROGRAM] = float(k); f.p[FX_PITCH] = float(at); f.p[FX_FEEDBACK] = at & 4 ? 1 : .2f; f.p[FX_REVERB] = at & 8 ? .4f : .6f; f.hz = 300; f.Run(4); f.level = 0; f.Run(1); const double a = f.Run(1); f.Run(20); least = std::min(least, a - f.Run(1)); }
    char t[80]; snprintf(t, 80, "%s: the shifter never goes on by itself, at any PITCH", k == FX_DAWN ? "DAWN" : k == FX_WILT ? "WILT" : "UNDERTOW"); Check(t, least > 15, least); }
  { double v[3]; for (int i = 0; i < 3; ++i) { Fx f; f.p[FX_PROGRAM] = FX_MIST; f.p[FX_DENSITY] = 0; f.p[FX_SIZE] = 0; f.p[FX_PITCH] = float(12 * i - 12); f.hz = 400; f.Run(3); f.Run(1); v[i] = f.Hz(); } Check("MIST: PITCH moves the cloud by octaves", fabs(v[0] - 200) < 8 && fabs(v[1] - 400) < 12 && fabs(v[2] - 800) < 20, v[0], v[2]); }
  { double v[3]; for (int i = 0; i < 3; ++i) { Fx f; f.p[FX_PROGRAM] = FX_MIST; f.p[FX_SHAPE] = .5f * i; f.Run(.5); v[i] = f.Run(.5); } Check("  SHAPE to the right: it rises slowly", v[2] < v[1] - 6, v[1], v[2]); }
  { bool ok = true; for (int i = 0; i < kNumPrograms; ++i) ok &= LockedValue(FX_PROGRAM, PlaceOf(FX_PROGRAM, float(i))) == i; for (int i = 0; i < 4; ++i) ok &= LockedValue(FX_PROGRAM, i / 3.0f) == i; Check("a step can hold every program, and older steps keep theirs", ok && StepTop(FX_PROGRAM) == FX_EMPTY); }
  // DUSTY SPRINGS
  const auto Spring = [](float density) { Fx* f = new Fx; f->p[FX_TYPE] = FX_SPRINGS; f->p[FX_DENSITY] = density; f->Run(.05); return std::unique_ptr<Fx>(f); };
  for (int tank = 0; tank < springs::kNumTanks; ++tank) { auto f = Spring(0); f->p[FX_QUALITY] = float(tank); f->level = .1; f->Run(1); const double on = f->Run(1); f->level = 0; f->Run(4); const double a = f->Run(1); f->p[FX_REVERB] = 0; f->Run(3); const double b = f->Run(1); char t[80]; snprintf(t, 80, "DUSTY SPRINGS, %s: rings, and REVERB ends it", springs::kTankNames[tank]); Check(t, on > -45 && on < -10 && a < on - 15 && b < -100, on, a); }
  { Springs s; static float p[NUM_PARAMS]; for (int i = 0; i < NUM_PARAMS; ++i) p[i] = d[i]; int most = 0; for (int q = 0; q < springs::kNumTanks; ++q) { p[FX_QUALITY] = float(q); float l[12] = { 0 }, r[12] = { 0 }; for (int i = 0; i < 400; ++i) s.Process(p, -1, l, r, 12); most = std::max(most, s.used()); } Check("  the coils fit in their memory", most > 15000 && most < 24 * 1024, most); }
  { auto f = Spring(1); f->level = .1; f->hz = 220; f->Run(2); f->p[FX_FREEZE] = 1; f->Run(1); f->level = 0; f->Run(2); const double a = f->Run(1); f->Run(20); const double b = f->Run(1); Check("  FREEZE: the strings ring on", fabs(a - b) < 4, a, b); }
  for (int at : { -24, -12, 0, 24 }) { auto f = Spring(1); f->p[FX_PITCH] = float(at); f->p[FX_FEEDBACK] = 1; f->level = .2; f->hz = 220; f->Run(3); f->level = 0; const double a = f->Run(1); f->Run(14); Check("  the shifters do not go on for ever", f->Run(1) < a - 50, at, f->Run(1)); }
  { auto f = Spring(.85f); f->level = 0; f->Run(3); const double a = f->Run(.2); f->p[FX_SEED] = 1; const double b = f->Run(.2); f->Run(8); const double c = f->Run(.5); Check("  SEED kicks the tank once", a < b - 15 && b > -30 && c < b - 40, b - a, b - c); }
  { Springs s; const auto Has = [&](float note) { int n = 0; for (int i = 0; i < 10; ++i) { const float x = 12 * log2f(s.string_hz(i) / 440) + 69 - note; n += fabsf(x - 12 * roundf(x / 12)) < .08f; } return n; };
    const auto Wait = [&](double t) { float l[12] = { 0 }, r[12] = { 0 }; for (int i = 0; i < t * 4000; ++i) s.Process(d, -1, l, r, 12); };
    const int open = Has(45); s.Heard(61); Wait(.1); const int one = Has(61), fifth = Has(68); Wait(2); for (float n : { 60.f, 64.f, 67.f }) s.Heard(n); Wait(.1);
    Check("  the strings take the notes that are played, and give the old ones back", open >= 3 && one == 5 && fifth == 5 && Has(61) == 0 && Has(60) + Has(64) + Has(67) == 10, one, Has(60)); }
  { Fx f; f.p[FX_TYPE] = FX_SPRINGS; unsigned s = 7; auto R = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / float(1 << 24); }; double top = 0; f.level = .5;
    for (int i = 0; i < 400; ++i) { for (int q = FX_DENSITY; q < EQ_ON; ++q) if (R() < .3f) { const float v = R(); f.p[q] = kParams[q].min + (v < .1f ? 0 : v > .9f ? 1 : R()) * (kParams[q].max - kParams[q].min); } if (i % 9 == 0) f.e.Heard(20 + 90 * R()); f.Run(.05); top = std::max(top, f.peak); }
    Check("  400 random settings in a row: no wild numbers", top < 3, top); }
  printf("%s\n", fails ? "FAILED" : "all good"); return fails;
}
