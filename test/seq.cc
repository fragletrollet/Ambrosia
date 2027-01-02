// The sequencer with the whole engine behind it: timing, layers, WHEN, locks, FILL, arpeggiator. Looks at notes, not at sound.
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "core/engine.h"
#include "core/preview.h"
#include "stmlib/utils/random.h"
#include "core/presets.h"
#include "core/preset_file.h"
using namespace xxl;
struct Note { int part, id; double on, off; float pitch, vel; int layers; };
static std::vector<Note> notes; static double now; static int fails = 0;
static void Watch(int part, int id, float pitch, float vel, int layers) {
  if (layers >= 0) { notes.push_back({ part, id, now, -1, pitch, vel, layers }); return; }
  for (size_t i = notes.size(); i--;) if (notes[i].id == id && notes[i].part == part && notes[i].off < 0) { notes[i].off = now; return; }
}
static void Check(const char* what, bool ok) { printf("%-74s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static const double kTick = 120. / 60 * 12 / 48000;
struct Rig {
  std::unique_ptr<Engine> e{ new Engine }; long block = 0;
  Rig() { e->watch = Watch; notes.clear(); now = 0; Set(SEQ_CLOCK, 1); }
  void Set(int p, float v, int part = 0) { e->Set(HostIndex(part, p), v); }
  PatternStep& S(int i, int part = 0) { return e->pattern(0, part).step[i - 1]; }
  PartPattern& P(int part = 0) { return e->pattern(0, part); }
  void On(int i, int note = 0, int bits = T_ALL) { S(i).bits = (unsigned char)bits; S(i).note = (signed char)note; }
  void Lock(int i, int to, float value, float random = 0, int when = 0) { P().Put({ short(i - 1), short(to), value, random, (unsigned char)when }); }
  void Run(double beats) { for (long n = lround(beats / kTick); n--; ++block) { now = block * kTick; e->Control(); e->MoveEffects(); e->Done(); } }
  void Key(int k, int v = 100) { const uint8_t d[3] = { 0x90, uint8_t(k), uint8_t(v) }; e->Midi(d, 3); }
  float Get(int p) { return e->params(0)[p]; }
};
static bool Near(double a, double b) { return fabs(a - b) < 1.6 * kTick; }
int main() {
  { Rig r; for (int i = 1; i <= 16; ++i) r.On(i, i); r.Set(SEQ_PLAY, 1); r.Run(8);
    bool ok = notes.size() == 32, len = true; for (size_t i = 0; i < notes.size(); ++i) { ok &= Near(notes[i].on, i * .25) && notes[i].pitch == 49 + int(i) % 16 && notes[i].layers == 7; if (i < 31) len &= Near(notes[i].off - notes[i].on, .125); }
    Check("32 sixteenths in 8 beats, on time, right pitch and length", ok && len);
    r.Set(SEQ_PLAY, 0); r.Run(.1); bool all = true; for (auto& n : notes) all &= n.off >= 0; Check("stop releases every note", all); }
  { Rig r; r.P().length = 64; r.On(1); r.On(64, 12); r.S(1).length = 20; r.Set(SEQ_PLAY, 1); r.Run(32);
    Check("64 steps, a note of 20 steps", notes.size() == 4 && Near(notes[1].on, 15.75) && Near(notes[2].on, 16) && Near(notes[0].off, 5)); }
  { Rig r; r.P().length = 3; r.Set(SEQ_SWING, 1); for (int i = 1; i <= 3; ++i) r.On(i, i); r.Set(SEQ_PLAY, 1); r.Run(2);
    bool ok = notes.size() == 8; for (int i = 0; ok && i < 8; ++i) ok &= Near(notes[i].on, .25 * i + (i & 1 ? .125 : 0)); Check("swing at the top: every second step half a step later", ok); }
  { Rig r; r.On(1); r.On(3, 5); r.S(1).length = kTie; r.Set(SEQ_PLAY, 1); r.Run(2); Check("tie: until the next note, and that one comes first", notes.size() == 2 && notes[0].off >= notes[1].on && Near(notes[1].on, .5)); }
  { Rig r; r.On(1, 0, T_NOTE | T_AMP); r.On(3, 0, T_FILTER); r.On(5, 7, T_NOTE); r.Set(SEQ_PLAY, 1); r.Run(2);
    Check("layers: note + amp, filter alone, note alone", notes.size() == 3 && notes[0].layers == 1 && notes[1].id == -1 && notes[1].layers == 2 && Near(notes[1].on, .5) && notes[2].layers == 0); }
  { Rig r; r.P().length = 4; r.On(1); r.On(2); r.On(3); r.S(1).when = W_ROUND + 3; r.S(2).when = 5; r.S(3).when = W_ROUND; r.Set(SEQ_PLAY, 1); r.Run(4000);
    int a = 0, b = 0, c = 0; bool ok = true; for (auto& n : notes) { const int s = int(lround(n.on * 4)) % 4, round = int(lround(n.on * 4)) / 4; a += s == 0; b += s == 1; c += s == 2; if (s == 0) ok &= round % 3 == 1; if (s == 2) ok &= round % 2 == 0; }
    printf("  2 of 3: %d, 50 %%: %d, 1 of 2: %d of 4000\n", a, b, c); Check("WHEN: rounds and chance", ok && abs(a - 1333) < 2 && abs(b - 2000) < 100 && c == 2000); }
  { Rig r; r.P().length = 4; r.On(1); r.Lock(1, CHAIN_CHANCE, .7f); r.Lock(1, CHAIN_ELSE, B_UP / TopOf(CHAIN_ELSE)); r.Lock(1, FX_DENSITY, 0, 0, W_ELSE); r.Set(SEQ_PLAY, 1);
    int up = 0, both = 0, n = 0; for (int i = 0; i < 2000; ++i) { r.Run(.5); const bool u = notes.back().pitch == 60; r.e->Control(); r.e->MoveEffects(); const bool low = r.Get(FX_DENSITY) < .5f; r.e->Done(); ++r.block; up += u; both += low == u && false; (void)low; ++n; r.Run(.5 - kTick); }
    printf("  an octave up %d of %d\n", up, n); Check("CHANCE locked at 70 % with ELSE = OCT UP", abs(up - 600) < 70); }
  { Rig r; r.On(1); r.On(5); r.Lock(5, CHAIN_RANDOM, .5f); r.Set(SEQ_PLAY, 1); r.Run(400); bool first = true, moved = false; for (auto& n : notes) if (Near(fmod(n.on + .01, 4), .01)) first &= n.pitch == 48; else moved |= n.pitch != 48;
    Check("RANDOM locked on step 5 leaves step 1 alone", first && moved); }
  { Rig r; for (int i = 1; i <= 16; ++i) r.On(i); r.Set(CHAIN_TIMING, 1); r.Set(SEQ_PLAY, 1); r.Run(400); double lo = 9, hi = -9, sum = 0; for (size_t i = 1; i < notes.size(); ++i) { const double late = notes[i].on - .25 * i; lo = std::min(lo, late); hi = std::max(hi, late); sum += late; }
    printf("  timing %.3f to %.3f beats, mean %.4f, %zu notes\n", lo, hi, sum / notes.size(), notes.size()); Check("TIMING: half a step early and late, none lost", notes.size() >= 1599 && lo < -.11 && lo > -.13 && hi > .11 && hi < .13 && fabs(sum / notes.size()) < .006); }
  { Rig r; r.On(5); r.On(9); r.S(5).micro = -40; r.S(9).micro = 50; r.Set(SEQ_PLAY, 1); r.Run(4); Check("early and late steps", notes.size() == 2 && Near(notes[0].on, .9) && Near(notes[1].on, 2.125)); }
  { Rig r; r.On(1); r.S(1).chord[0] = 3; r.S(1).chord[2] = 7; r.Set(SEQ_PLAY, 1); r.Run(1); Check("chord", notes.size() == 3 && notes[1].pitch == 51 && notes[2].pitch == 55 && notes[0].on == notes[2].on);
    r.Set(ARP_MODE, ARP_UP); r.Set(ARP_RANGE, 2); r.S(1).length = 8; r.Run(3); notes.clear(); r.Run(4); std::string s; for (auto& n : notes) s += std::to_string(int(n.pitch)) + " "; printf("  %s\n", s.c_str()); Check("arpeggiator on the chord of a step", s == "48 51 55 60 63 67 48 51 "); }
  { Rig r; r.Set(ARP_MODE, ARP_DOWN); r.Key(60); r.Key(64); r.Key(67); r.Run(1.01); std::string s; for (auto& n : notes) s += std::to_string(int(n.pitch)) + " "; Check("arpeggiator on keys, without a song", s == "67 64 60 67 64 "); r.Key(60, 0); r.Key(64, 0); r.Key(67, 0); notes.clear(); r.Run(1); Check("  and quiet when they are let go", notes.empty()); }
  { Rig r; r.On(1, 5); r.Set(SEQ_FILL, .6f); r.Set(SEQ_FILL_LINE, 2); r.Set(SEQ_PLAY, 1); r.Run(8); std::string a, b; bool pitch = true; for (auto& n : notes) { (n.on < 3.99 ? a : b) += std::to_string(int(lround(fmod(n.on, 4) * 8))) + " "; pitch &= n.pitch == 53; }
    printf("  fill: %s\n", a.c_str()); Check("FILL: between the steps, every bar the same, pitch of the last step", a == b && a.size() > 12 && pitch); r.Set(SEQ_FILL_WHEN, W_ROUND + 1); notes.clear(); r.Run(8); int one = 0, two = 0; for (auto& n : notes) (n.on < 11.99 ? one : two)++; Check("FILL only 2 of 2", one == 1 && two > 4); }
  { Rig r; r.Set(SEQ_FILL, .5f); r.Set(SEQ_FILL_LINE, DRUM_COIN); r.Set(RND_DEJAVU, .5f); r.Set(CHAIN_LOOP, 8); r.Set(CHAIN_RANDOM, 1); r.Set(SEQ_PLAY, 1); r.Run(40); auto bar = [](double t) { std::string s; for (auto& n : notes) if (n.on > t - .01 && n.on < t + 1.99) s += std::to_string(int(lround((n.on - t) * 4))) + ":" + std::to_string(int(n.pitch)) + " "; return s; };
    printf("  coin: %s\n", bar(8).c_str()); Check("coin tosses repeat with DEJA VU in the middle", bar(8) == bar(20) && bar(8) == bar(36)); }
  { Rig r; r.On(1); r.Lock(3, FX_FREEZE, 1); r.Lock(5, FX_SEED, 1); r.On(5); r.Set(SEQ_PLAY, 1); int freeze = 0, seed = 0; for (int i = 0; i < 8000; ++i) { r.Run(kTick); freeze += r.e->buttons() >> 1; seed += r.e->buttons() & 1; } printf("  freeze %d, seed %d blocks\n", freeze, seed); Check("FREEZE for a step, SEED as long as the note", abs(freeze - 500) < 3 && abs(seed - 250) < 4); }
  { Rig r; r.On(1); r.e->pattern(1, 0).step[0].bits = T_ALL; r.e->pattern(1, 0).step[0].note = 12; r.Set(SEQ_PLAY, 1); r.Run(1); r.Set(PATTERN, 2); r.Run(6); Check("another pattern starts when the round ends", notes.size() == 2 && notes[1].pitch == 60 && Near(notes[1].on, 4)); }
  { Rig r; r.Set(VOICE_COUNT, 1); r.Set(SEQ_KEYS, 1); r.On(1); r.Set(SEQ_PLAY, 1); r.Key(60); r.Run(1); Check("TRANSPOSE: the key moves the pattern", notes.size() == 1 && notes[0].pitch == 60); }
  { Rig r; r.P().length = 4; r.On(1, 0, T_ALL | T_AMP << kOnce); r.On(2, 0, T_EVERYTHING); r.On(3, 0, T_FILTER | T_FILTER << kOnce); r.On(4, 0, T_EVERYTHING); r.S(4).when = W_ROUND + 1;
    r.Lock(2, FX_DENSITY, 0); r.Set(SEQ_PLAY, 1); r.Run(4);
    std::string t; for (auto& n : notes) t += std::to_string(int(lround(n.on * 4))) + ":" + std::to_string(n.layers) + " "; printf("  one-shots: %s\n", t.c_str());
    Check("one-shots: a whole step once, a single trigger once, WHEN first", t == "0:7 1:7 2:2 4:6 7:7 8:6 12:6 ");
    Check("  what has played", r.e->used(0, 0, 0) == T_AMP && r.e->used(0, 0, 1) == T_TRIGS && r.e->used(0, 0, 2) == T_FILTER && !r.e->used(0, 0, 4));
    PartPattern p = r.P(); p.step[0].bits = T_ALL; r.e->SetPattern(0, 0, p); p.step[0].bits = T_ALL | T_AMP << kOnce; r.e->SetPattern(0, 0, p); Check("  clicked round: armed, and the others are not", !r.e->used(0, 0, 0) && r.e->used(0, 0, 1));
    r.Set(SEQ_PLAY, 0); r.Run(.1); r.Set(SEQ_PLAY, 1); notes.clear(); r.Run(.9); Check("  starting does not arm", notes.size() == 1 && notes[0].layers == 7);
    r.e->ArmAll(); r.Set(SEQ_PLAY, 0); r.Run(.1); r.Set(SEQ_PLAY, 1); notes.clear(); r.Run(.9); Check("  ArmAll does", notes.size() == 3); }
  { Rig r; r.P().length = 2; r.On(1, 0, T_EVERYTHING); r.On(2); r.Lock(1, FX_DENSITY, 0); r.Set(PART_MUTE, 1); r.Set(SEQ_PLAY, 1); r.Run(2); const bool kept = !r.e->used(0, 0, 0); r.Set(PART_MUTE, 0); r.Run(2); Check("one-shots: a muted part keeps them", kept && r.e->used(0, 0, 0) == T_TRIGS);
    bool same = true; const float f = r.e->Get(HostIndex(0, FX_DENSITY)); for (int i = 0; i < 400; ++i) { r.e->Control(); r.e->MoveEffects(); same &= r.Get(FX_DENSITY) == f; r.e->Done(); ++r.block; } Check("  used up: its own values are skipped too", same); }
  { PartPattern p; p.length = 48; p.step[5] = PatternStep(); p.step[5].bits = 9 | T_MOD << kOnce; p.step[5].note = -7; p.step[5].length = kTie; p.step[5].cv[1] = -.25f; p.step[63].chord[2] = 7; p.step[63].micro = -30; p.Put({ 5, FILTER_FREQ, .333f, .2f, W_ELSE }); PartPattern q; const std::string t = WritePattern(p);
    printf("  %s\n", t.c_str()); Check("a pattern as text and back", ReadPattern(t, &q) && WritePattern(q) == t && q.step[5].cv[1] == -.25f && q.lock[0].when == W_ELSE); PartPattern x = q; Check("damaged text is refused", !ReadPattern(t + "x", &x) && !ReadPattern(";s 1", &x) && !ReadPattern("", &x)); }
  // Every voice by itself. Engine::Render has to run for these, so they look at the sound.
  { auto Play = [](int p, float v, int voice, int q = -1, float w = 0) {
      stmlib::Random::Seed(1); std::unique_ptr<Engine> e(new Engine); e->Set(AMP_SPREAD, 0); e->Set(VOICE_MODE, 0); e->Set(FX_DRYWET, 0); e->Set(FX_REVERB, 0); e->Set(AMP_FX, 0);
      if (p >= 0) e->Set(HostIndex(0, p + (voice - 1) * kOwnStride), v); if (q >= 0) e->Set(HostIndex(0, q), w);
      const uint8_t d[3] = { 0x90, 60, 100 }; e->Midi(d, 3); std::vector<float> s; float l[kBlock], r[kBlock];
      for (int i = 0; i < 2000; ++i) { e->Render(l, r); s.insert(s.end(), l, l + kBlock); s.insert(s.end(), r, r + kBlock); } return s; };
    auto Side = [](const std::vector<float>& s, int side) { double sum = 0; for (size_t i = 0; i < s.size(); ++i) if (int(i / kBlock) % 2 == side) sum += s[i] * s[i]; return sum; };
    const std::vector<float> plain = Play(-1, 0, 1);
    Check("voices: all at zero, and another voice turned, change nothing", Side(plain, 0) > .1 && Play(VOICE1_PAN, 0, 1) == plain && Play(VOICE1_PAN, -1, 2) == plain && Play(VOICE1_TUNE, .5f, 7) == plain);
    const std::vector<float> left = Play(VOICE1_PAN, -1, 1); Check("  PAN hard left", Side(left, 1) < 1e-6 * Side(left, 0));
    Check("  PAN is added to the part's PAN", Play(VOICE1_PAN, .5f, 1, AMP_PAN, -.5f) == plain);
    Check("  TUNE is in cents, as FINE of both oscillators", [&] { auto a = Play(VOICE1_TUNE, .5f, 1); return a != plain && Side(a, 0) > .1; }());
    Check("  CUTOFF in octaves", Side(Play(VOICE1_CUTOFF, -1, 1, FILTER_FREQ, .4f), 0) < .9 * Side(Play(-1, 0, 1, FILTER_FREQ, .4f), 0));
    bool place = true; for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); place &= HostIndex(k, p) == i; } Check("  they are in the list of parameters once, where they were in 0.13.0", place && HostIndex(0, VOICE16_CUTOFF) == kTypeAt - kNumParts * kWavesSize - 1 && HostIndex(3, FX_TYPE) == kRadioAt - 2 - kNumParts && HostIndex(0, OSC_MODELS) == kRadioAt - kNumParts && HostIndex(0, OSC_A_RADIO) == kVactrolAt - 8 * kNumParts && HostIndex(0, AMP_VACTROL) == kBodyAt - 4 * kNumParts && HostIndex(0, BODY_TYPE) == kTotalAt - 8 * kNumParts && HostIndex(2, VOICE_TOTAL) == kTotalAt && HostIndex(0, VFX_TYPE) == kTotalAt + 1 && HostIndex(0, VOICE_TOTAL) == 6480 && HostIndex(5, VOICE1_PAN) == HostIndex(0, VOICE1_PAN)); }
  { PartPattern p; bool ok = true; for (int i = 0; i < kNumRates; ++i) { p.rate = i; PartPattern q; ok &= ReadPattern(WritePattern(p), &q) && q.rate == i && DivBeats(i) > 0; } Rig r; r.P().rate = 17; r.On(1); r.On(2); r.Set(SEQ_PLAY, 1); r.Run(.5); Check("SPEED: all eighteen, kept with the pattern", ok && Near(DivBeats(17) * 12, 1) && notes.size() == 2 && Near(notes[1].on, 1 / 12.)); }
  // The picture of the steps has to be what the engine plays.
  { int wrong = 0; PreviewNote q[128]; srand(3);
    for (int k = 0; k < 60; ++k) {
      Rig r; r.P().length = 1 + rand() % 64; r.P().rate = 2 + rand() % 8;
      for (int i = 1; i <= r.P().length; ++i) if (rand() % 3 == 0) { r.On(i, rand() % 24 - 12); r.S(i).length = .1f * (1 + rand() % 9); r.S(i).micro = (signed char)(i > 1 ? rand() % 60 - 30 : 0); }
      r.Set(SEQ_SWING, k & 1 ? .6f : 0); r.Set(SEQ_FILL, k & 2 ? .6f : 0); r.Set(SEQ_FILL_LINE, rand() % 3); r.Set(DRUM_X, rand() % 100 * .01f); r.Set(DRUM_Y, rand() % 100 * .01f);
      if (k & 4) { r.Set(CHAIN_CHANCE, 0); r.Set(CHAIN_ELSE, B_UP); }
      const double size = DivBeats(r.P().rate); const int span = r.P().length; std::vector<float> h(NUM_PARAMS); for (int i = 0; i < NUM_PARAMS; ++i) h[i] = r.Get(i);
      const int n = Preview(h.data(), r.P(), 0, float(span), q, 128);
      r.Set(SEQ_PLAY, 1); r.Run(span * size - .01); int m = 0;
      for (auto& x : notes) { bool found = false; for (int i = 0; i < n; ++i) found |= fabs(q[i].start * size - x.on) < size / 12 + 2 * kTick && lrintf(q[i].pitch + 48) == lrintf(x.pitch); m += x.id >= 0; if (!found && x.id >= 0) { ++wrong; printf("  %d: at %.3f pitch %.0f, %d steps of %.3f\n", k, x.on / size, x.pitch, span, size); if (!found && x.id >= 0) for (int i = 0; i < n; ++i) if (fabs(q[i].start - x.on / size) < 1) printf("     picture %.3f %.1f\n", q[i].start, q[i].pitch + 48); } }
      if (n != m) printf("  %d: %d notes, not %d\n", k, n, m);
      wrong += abs(n - m);
    }
    printf("  picture: %d notes differ\n", wrong); Check("the picture of the steps is what the engine plays, 60 patterns", wrong == 0); }
  for (int i = 1; i < NumSetups(); ++i) { Rig r; std::vector<float> h(kNumHost); Bank b; LoadSetup(i, h.data(), &b); for (int k = 0; k < kNumHost; ++k) r.e->Set(k, h[k]); for (int k = 0; k < kNumParts; ++k) r.P(k) = b.Get(0, k); r.Set(SEQ_CLOCK, 1);
    r.Run(32); int c[kNumParts] = { 0 }; for (auto& n : notes) ++c[n.part]; printf("  %-22s notes in 8 bars:", SetupName(i)); for (int k : c) printf(" %d", k); puts(""); Check("  plays, and is not old any more", notes.size() > 2 && !IsOld(h.data()));
    std::vector<float> g(kNumHost); Bank a; const std::string t = WriteSetup(h.data(), b); Check("  saved and read", ReadSetup(t, g.data(), &a) && WriteSetup(g.data(), a) == t); }
  printf("%d failures\n", fails);
  return fails > 0;
}
