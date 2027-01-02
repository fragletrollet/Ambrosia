// PIANO: in tune over the whole keyboard, every note its own pitch, no clicks, the tape, and the second set of stations.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "core/banks.h"
#include "core/engine.h"
#include "core/piano.h"
#include "core/preset_file.h"
#include "core/presets.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
using namespace xxl;
typedef std::vector<float> Sound;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-4s %s  %.4g %.4g\n", ok ? "ok" : "FAIL", what, a, b); fails += !ok; }
static double Level(const Sound& x, double from = 0, double to = 1e9) { double s = 1e-20; size_t a = size_t(from * 48000), b = std::min(x.size(), size_t(to * 48000)); for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return 10 * log10(s / std::max<size_t>(1, b - a)); }
// How strong a tone is that fits into a window.
static double Tone(const Sound& x, double hz, double from, double len) {
  double re = 0, im = 0; const int a = int(from * 48000), n = int(len * 48000);
  for (int i = 0; i < n && a + i < int(x.size()); ++i) { const double w = .5 - .5 * cos(2 * M_PI * i / n), p = 2 * M_PI * hz * i / 48000; re += w * x[a + i] * cos(p); im += w * x[a + i] * sin(p); }
  return 4 * sqrt(re * re + im * im) / n;
}
// Where the strongest tone near hz is, in cents.
static double Cents(const Sound& x, double hz, double from, double len) { double best = 0, at = 0; for (double c = -60; c <= 60; c += 2) { const double t = Tone(x, hz * exp2(c / 1200), from, len); if (t > best) { best = t; at = c; } } return at; }
struct One {
  Piano p; Tape t; PianoKnobs k = { PIANO_GRAND, 60, 60, 60, 0, .5f, 0, .75f, false, true }; Sound out;
  One() { p.Init(7); t.Init(3); }
  void Run(int blocks, bool strike = false) { for (int i = 0; i < blocks; ++i) { float x[kBlock]; k.strike = strike && !i; t.Process(); p.Process(&BuiltInPianos(), &t, k, x); out.insert(out.end(), x, x + kBlock); } }
  void Key(int n, double s) { k.note = k.pitch = float(n); Run(int(s * 4000), true); }
};
static void Write(const std::string& name, const Sound& l, const Sound& r) {
  FILE* f = fopen(name.c_str(), "wb"); if (!f) return;
  const uint32_t n = uint32_t(l.size() * 4), h[11] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n };
  fwrite(h, 4, 11, f); for (size_t i = 0; i < l.size(); ++i) { const int16_t v[2] = { int16_t(lrintf(std::max(-1.0f, std::min(1.0f, l[i])) * 32767)), int16_t(lrintf(std::max(-1.0f, std::min(1.0f, r[i])) * 32767)) }; fwrite(v, 2, 2, f); } fclose(f);
}
int main(int argc, char** argv) {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  const auto begun = std::chrono::steady_clock::now(); const PianoSet& set = BuiltInPianos(); const double made = std::chrono::duration<double>(std::chrono::steady_clock::now() - begun).count();
  Check("seconds to unpack the pianos", made < 10, made);
  for (int q = 0; q < 2; ++q) { bool fine = set.piano[q].count >= 18; for (int i = 0; i < set.piano[q].count; ++i) { const PianoSet::Note& n = set.piano[q].at[i]; fine &= n.length > 48000 && (!i || (n.key > (&n)[-1].key && n.key - (&n)[-1].key <= 4.3f)); } Check("  notes from low to high, never more than four keys apart", fine, set.piano[q].count); }
  for (int kind : { PIANO_GRAND, PIANO_UPRIGHT, PIANO_TAPE }) {
    double worst = 0, low = 0, high = -99, edge = 0; int at = 0; std::string line;
    for (int n = 24; n <= 100; n += 1) {
      One o; o.k.kind = kind; o.k.age = 0; if (kind == PIANO_TAPE) { o.k.tone = .8f; } o.Key(n, 2.2);
      const double hz = 440 * exp2((n - 69) / 12.0), c = n < 40 ? Cents(o.out, 2 * hz, .15, 1.2) : Cents(o.out, hz, .1, n < 90 ? 1.2 : .4); if (fabs(c) > fabs(worst)) { worst = c; at = n; }
      const double l = Level(o.out, 0, .8); low = std::min(low, l); high = std::max(high, l); if (n % 6 == 0) line += " " + std::to_string(n) + ":" + std::to_string(int(c)) + "c/" + std::to_string(int(l)) + "dB";
      edge = std::max(edge, double(fabsf(o.out[0])));
    }
    printf("     %s\n", line.c_str());
    Check(kind == PIANO_GRAND ? "GRAND: furthest out of tune, cents, and the key" : kind == PIANO_UPRIGHT ? "UPRIGHT: the same" : "OLD TAPE: the same. It wanders a little", fabs(worst) < (kind == PIANO_TAPE ? 30 : 16), worst, at);
    Check("  loudness of all keys, dB: quietest and loudest", high - low < 11, low, high); Check("  starts at zero", edge < .01, edge);
  }
  // Two voices, two pitches.
  { One a, b; a.Key(57, 1); b.Key(64, 1); Sound s = a.out; for (size_t i = 0; i < s.size(); ++i) s[i] += b.out[i]; Check("a chord: both tones", Tone(s, 220, .1, .8) > .01 && Tone(s, 329.6, .1, .8) > .01, Tone(s, 220, .1, .8), Tone(s, 329.6, .1, .8)); }
  const auto jump = [](const Sound& x, size_t a, size_t b) { double m = 0; for (size_t i = a + 2; i < b; ++i) m = std::max(m, fabs(double(x[i]) - 2 * x[i - 1] + x[i - 2])); return m; };
  { One o; o.Key(48, .5); const double calm = jump(o.out, 12000, 24000); o.Key(51, .5); Check("struck again while it sounds: no click", jump(o.out, 23900, 24100) < std::max(4 * calm, .01), jump(o.out, 23900, 24100), calm); }
  { One o; o.Key(60, .2); for (int i = 0; i < 4000; ++i) { o.k.pitch = 60 + 12 * sinf(i * .002f); o.k.age = i / 4000.0f; o.k.tone = .5f + .5f * sinf(i * .003f); o.Run(1); } double top = 0; for (float v : o.out) top = std::max(top, double(fabsf(v))); Check("bending and turning everything: smooth", jump(o.out, 9600, o.out.size()) < .08 && top < 1, jump(o.out, 9600, o.out.size()), top); }
  { One o, p; o.Key(69, 2); p.k.wood = 1; p.Key(69, 1); p.k.gate = false; p.Run(4000); double d = 0, e = 0; for (int i = 0; i < 9600; ++i) d = std::max(d, double(fabsf(p.out[i] - o.out[i]))); for (int i = 48000; i < 60000; ++i) e = std::max(e, double(fabsf(p.out[i] - o.out[i]))); Check("MORPH: the wood when a key goes down, and when it comes up", d > .02 && e > .02, d, e); }
  // The tape.
  { Tape t; t.Init(5); double lo = 9, hi = -9, sum = 0, step = 0, was = 0; const int n = 4000 * 60; for (int i = 0; i < n; ++i) { t.Process(); const double b = t.bend(); lo = std::min(lo, b); hi = std::max(hi, b); sum += b * b; if (i) step = std::max(step, fabs(b - was)); was = b; } Check("TAPE fully worn: semitones, root mean square and furthest", sqrt(sum / n) > .25 && sqrt(sum / n) < .6 && hi < 2 && lo > -2, sqrt(sum / n), std::max(hi, -lo)); Check("  it moves, it never jumps", step < .05, step); }
  { One a, b, c; a.Key(69, 8); b.k.age = .5f; b.k.kind = PIANO_TAPE; b.Key(69, 8); c.k.kind = PIANO_TAPE; c.k.age = 1; c.Key(69, 8); Check("  hiss after the note has gone, dB: no tape, half worn", Level(a.out, 7, 8) < -70 && Level(b.out, 7, 8) > -62 && Level(b.out, 7, 8) < -40, Level(a.out, 7, 8), Level(b.out, 7, 8)); Check("  fully worn", Level(c.out, 7, 8) > Level(b.out, 7, 8) + 4, Level(c.out, 7, 8)); }
  { Piano p; p.Init(1); PianoKnobs k = { PIANO_GRAND, 60, 60, 60, 1, 1, 1, 1, true, true }; float x[kBlock]; p.Process(nullptr, nullptr, k, x); bool quiet = true; for (float v : x) quiet &= v == 0; Check("without recordings: silence", quiet); }
  // DRUMS: one drum on each key, its own pitch an octave further down, three strengths, two takes.
  { bool there = true, apart = true, low = true; double quiet = 0, loud = -99; std::string line;
    for (int d = 0; d < 12; ++d) {
      const PianoSet::Drum& q = set.drum[d]; there &= q.layers >= 1 && q.layers <= 3; for (int j = 0; j < q.layers; ++j) for (int t = 0; t < 2; ++t) there &= q.at[j][t].data && q.at[j][t].length > 2000;
      const auto hit = [&](int key, float v, int takes = 1) { One o; o.k.kind = PIANO_DRUMS; o.k.wood = 1; o.k.tone = 1; o.k.velocity = v; for (int t = 0; t < takes; ++t) { o.out.clear(); o.k.key = float(key); o.Key(key, 1); } return o.out; };
      const Sound x = hit(60 + d, 1), y = hit(60 + d, 1, 2), z = hit(48 + d, 1), soft = hit(60 + d, .1f);
      double e = 0, f = 0; for (size_t i = 0; i < x.size(); ++i) { e += fabs(x[i] - y[i]); f += fabs(x[i]); } apart &= e > .05 * f;
      // An octave lower is the same drum at half the speed: every second sample of it is the drum (it is smooth enough for that, below 2 kHz)
      double a = 0, b = 0, c = 0; float p = 0, r = 0; Sound u(x.size()), w(x.size()); for (size_t i = 0; i < x.size(); ++i) { p += .2f * (x[i] - p); u[i] = p; r += .1056f * (z[i] - r); w[i] = r; } for (size_t i = 100; i < x.size() / 2; ++i) { a += u[i] * w[2 * i]; b += u[i] * u[i]; c += w[2 * i] * w[2 * i]; } low &= a / sqrt(b * c + 1e-20) > .97;
      const double l = Level(x, 0, .2); quiet = std::min(quiet, l); loud = std::max(loud, l); line += " " + std::to_string(int(l)) + "/" + std::to_string(int(Level(soft, 0, .2)));
    }
    printf("     hard/soft, dB:%s\n", line.c_str()); Check("DRUMS: twelve, all layers there", there); Check("  the second hit is another take", apart); Check("  an octave lower is half the speed", low); Check("  loudness, dB: quietest and loudest", loud < 0 && quiet > -45, quiet, loud); }
  { One a, b; for (One* o : { &a, &b }) { o->k.kind = PIANO_DRUMS; o->k.wood = o == &a; o->k.velocity = 1; o->k.key = 60; o->Key(60, 1); } Check("  MORPH: a hand on the skin, dB after half a second", Level(a.out, .5, .8) > Level(b.out, .5, .8) + 30, Level(a.out, .5, .8), Level(b.out, .5, .8)); }
  { One o; o.k.kind = PIANO_DRUMS; o.k.wood = .3f; o.k.key = 60; o.Key(60, .05); const double calm = jump(o.out, 1200, 2400); o.Key(60, .05); Check("  struck again at once: no click", jump(o.out, 2390, 2400 + 20) < std::max(4 * calm, .02), jump(o.out, 2390, 2420), calm); }
  { Check("DRUMS are not in RADIO 1 and 2 of old songs", PIANO_DRUMS == 6 && TopOf(OSC_A_RADIO) >= 6); StationList v; v.set = SET_VOICES; Check("*VOICES is kept", ReadStations("*VOICES") == v && v.Count() == kVoiceStations); const StationSet& c = BuiltInStations(SET_VOICES); bool fine = c.count == kVoiceStations; for (int i = 0; i < c.count; ++i) { double top = 0; for (int k = 0; k < c.at[i].length; ++k) top = std::max(top, fabs(c.at[i].data[k] / 32768.0)); fine &= top < .999 && top > .25 && BuiltInLength(i, SET_VOICES) == c.at[i].length; printf("     %-14s %5.1f s  peak %.2f\n", BuiltInName(i, SET_VOICES), c.at[i].length / 48000.0, top); } Check("VOICES: every station there", fine); }
  { StationList v; v.set = SET_SOUL; Check("*SOUL is kept", WriteStations(v) == "*SOUL" && ReadStations("*SOUL") == v && v.Count() == kSoulStations); const StationSet& c = BuiltInStations(SET_SOUL); bool fine = c.count == kSoulStations; for (int i = 0; i < c.count; ++i) { double top = 0; for (int k = 0; k < c.at[i].length; ++k) top = std::max(top, fabs(c.at[i].data[k] / 32768.0)); fine &= top < .9 && top > .25 && BuiltInLength(i, SET_SOUL) == c.at[i].length; printf("     %-14s %5.1f s  peak %.2f\n", BuiltInName(i, SET_SOUL), c.at[i].length / 48000.0, top); } Check("SOUL: every station there", fine);
    const char* const order[] = { "WHISPERS", "LULLABY", "PRAYER", "SIREN", "CASTRATO" }; bool same = kVoiceStations == 5; for (int i = 0; i < 5; ++i) same &= !strcmp(BuiltInName(i, SET_VOICES), order[i]); Check("VOICES is as it was", same); }
  // In the synth.
  { std::vector<float> h(kNumHost); Bank bank; Waves waves; StationList l; l.set = SET_CHAMBER; LoadSetup(0, h.data(), &bank); for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); h[i] = DefaultOf(part, p); } h[HostIndex(1, OSC_A_RADIO)] = PIANO_TAPE; h[HostIndex(2, OSC_A_RADIO)] = 1; h[HostIndex(2, OSC_A_HARMONICS)] = 2.5f / 12; h[HostIndex(2, OSC_A_MORPH)] = .5f; h[HostIndex(2, OSC_A_MORPH_MOD)] = 0;
    const std::string t = WriteSetup(h.data(), bank, waves, l); std::vector<float> g(kNumHost); StationList got; Check("a SETUP keeps PIANO, and a clean station of CHAMBER moves to the list of today", ReadSetup(t, g.data(), &bank, &waves, &got) && g[HostIndex(1, OSC_A_RADIO)] == PIANO_TAPE && got == StationList() && StationSet::Place(g[HostIndex(2, OSC_A_HARMONICS)], got.Count()) == D_LOW_SECTION && l.Count() == 12 && ReadStations("*CHAMBER") == l && ReadStations("*").set == SET_FIRST_30 && ReadStations("").set == SET_FIRST_TEN); }
  Check("old steps with RADIO 1 and 2 keep them", LockedValue(OSC_A_RADIO, .5f) == 1 && LockedValue(OSC_A_RADIO, 1) == 2 && LockedValue(OSC_B_RADIO, 0) == 0);
  { const StationSet& c = BuiltInStations(SET_CHAMBER); bool fine = c.count == 12; long all = 0; for (int i = 0; i < c.count; ++i) { double s = 0, top = 0; for (int k = 0; k < c.at[i].length; ++k) { const double v = c.at[i].data[k] / 32768.0; s += v * v; top = std::max(top, fabs(v)); } all += c.at[i].length; fine &= top < .999 && top > .25 && BuiltInLength(i, SET_CHAMBER) == c.at[i].length; printf("     %-14s %5.1f s  %.1f dB  peak %.2f\n", BuiltInName(i, SET_CHAMBER), c.at[i].length / 48000.0, 10 * log10(s / c.at[i].length), top); } Check("CHAMBER: twelve stations, and all fit the memory", fine && all < kStationSamples, all / 48000.0); }
  int first = 1; while (strcmp(kPresets[first + 4].name, "Piano in the dark")) ++first;
  int empty = 1; while (strcmp(SetupName(empty), "Empty hall")) ++empty;
  for (int i = first; i < first + 6; ++i) {
    const bool setup = i == first + 5; Engine e; static const WaveSet w = ReadyBanks(); e.SetWaves(&w); e.SetPianos(&set); e.SetStations(&BuiltInStations());
    std::vector<float> h(kNumHost); for (int k = 0; k < kNumHost; ++k) { int part, p; FromHost(k, &part, &p); h[k] = DefaultOf(part, p); }
    Bank bank; if (setup) LoadSetup(empty, h.data(), &bank); else LoadSound(i, 0, h.data());
    for (int k = 0; k < kNumHost; ++k) e.Set(k, h[k]); for (int a = 0; a < kNumPatterns; ++a) for (int b = 0; b < kNumParts; ++b) e.SetPattern(a, b, bank.Get(a, b));
    Sound l, r; const auto t0 = std::chrono::steady_clock::now();
    // A minor, wide and slow. Chords of four notes, then a low one alone.
    const int chords[5][5] = { { 45, 57, 64, 72, 0 }, { 41, 57, 60, 67, 0 }, { 38, 53, 60, 65, 0 }, { 40, 55, 59, 66, 71 }, { 33, 0, 0, 0, 0 } }; const double total = setup ? 48 : 24;
    for (int b = 0; b < int(total * 4000); ++b) {
      if (!setup) for (int q = 0; q < 5; ++q) for (int j = 0; j < 5; ++j) if (chords[q][j]) { const int at = int((q * 4.4 + j * (q == 3 ? .5 : .035)) * 4000); uint8_t on[3] = { 0x90, uint8_t(chords[q][j]), uint8_t(j ? 88 : 70) }, off[3] = { 0x80, on[1], 0 }; if (b == at) e.Midi(on, 3); if (b == int((q * 4.4 + 3.5) * 4000)) e.Midi(off, 3); }
      float x[kBlock], y[kBlock]; e.Render(x, y); l.insert(l.end(), x, x + kBlock); r.insert(r.end(), y, y + kBlock);
    }
    const double load = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / total; double top = 0; bool bad = false; for (float v : l) { top = std::max(top, double(fabsf(v))); bad |= !std::isfinite(v); }
    const char* const name = setup ? SetupName(empty) : kPresets[i].name; char t[90]; snprintf(t, sizeof(t), "%s: level in dB and peak. Load %.1f %%", name, 100 * load); Check(t, !bad && top > .05 && top < 1 && Level(l) > -40, Level(l), top);
    if (argc > 1) Write(std::string(argv[1]) + "/" + name + ".wav", l, r);
  }
  printf(fails ? "%d FAILED\n" : "ALL GOOD\n", fails); return fails != 0;
}
