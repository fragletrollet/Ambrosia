// FRAMES: the way between two states. Ends as saved, nothing lost, nothing that is not a number.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

#include "core/banks.h"
#include "core/engine.h"
#include "core/piano.h"
#include "core/preset_file.h"
#include "core/morphs.h"
#include "core/presets.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
using namespace xxl;

static int bad = 0, chance = 1;
static void Check(bool ok, const char* what) { if (!ok) { printf("FAILED: %s\n", what); ++bad; } }
static float R() { return rand() / (RAND_MAX + 1.0f); }
typedef std::vector<float> Values;
static Values Normal() { Values h(kNumHost); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); h[i] = DefaultOf(k, p); } return h; }
static Values Sound(int i, int voices = 4) { Values h = Normal(); LoadSound(i, 0, h.data()); h[VOICE_COUNT] = voices; return h; }
static void SoundThere(There* t, int i) { *t = There(); t->parts = 1; const Values h = Sound(i); std::copy(h.begin(), h.end(), t->v); }
static void Key(Engine& e, int key, int velocity, int channel = 0) { const uint8_t m[3] = { uint8_t(0x90 | channel), uint8_t(key), uint8_t(velocity) }; e.Midi(m, 3); }
struct Rig {
  std::unique_ptr<Engine> e; std::unique_ptr<Engine::Away> a;
  explicit Rig(const Values& h) { static const WaveSet w = ReadyBanks(); srand(chance); e.reset(new Engine); e->SetWaves(&w); e->SetPianos(&BuiltInPianos()); e->SetStations(&BuiltInStations()); for (int i = 0; i < kNumHost; ++i) e->Set(i, h[i]); }
  void Go(const There& t) { a.reset(new Engine::Away); a->there = t; e->SetAway(a.get()); }
  std::vector<float> Play(int blocks) { std::vector<float> out; float l[kBlock], r[kBlock]; for (int i = 0; i < blocks; ++i) { e->Render(l, r); out.insert(out.end(), l, l + kBlock); } return out; }
};
static double Rms(const std::vector<float>& x) { double s = 0; for (float v : x) s += v * v; return sqrt(s / x.size()); }

static int Named(const char* name) { int i = 1; while (i < NumSetups() && strcmp(SetupName(i), name)) ++i; return i; }      // the order of the list changes
int main(int argc, char** argv) {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  // Every factory sound at 0 is what it is without FRAMES: to the bit if the two can glide and nobody draws lots. If a voice plays two insides, both draw from the
  // same random numbers, and it is only as loud. So is the one it goes to, at 1.
  for (int i = 1; i < kNumPresets; i += argc > 1 ? 1 : 5) {
    const int j = 1 + (i * 7) % (kNumPresets - 1);
    There to; SoundThere(&to, j); const float set[4] = { 0, 0, 1, 1 };
    // Without, at 0, at 1, and the other one without. Some sounds draw lots: those are played a few times.
    double level[4] = { 0 }; bool two = false, same = true;
    const auto Far = [&](int a, int b, double by) { return level[a] > by * level[b] || level[b] > by * level[a]; };
    for (chance = 1; chance <= 40 && (chance == 1 || (!same && Far(0, 1, two ? 1.25 : 1.05)) || Far(2, 3, 1.4)); ++chance) {
      std::vector<float> out[4];
      for (int way = 0; way < 4; ++way) {
        Rig g(Sound(way == 3 ? j : i)); g.e->Set(HostIndex(0, FRAME), set[way]); if (way == 1 || way == 2) g.Go(to);
        g.Play(20); Key(*g.e, 45, 100); Key(*g.e, 60, 100); out[way] = g.Play(1500); level[way] += Rms(out[way]); if (way == 1) two = g.a->frames.two(0);
      }
      same &= out[0] == out[1];
    }
    chance = 1;
    if (!same && Far(0, 1, two ? 1.3 : 1.1)) { printf("%s %.2f: ", kPresets[i].name, level[1] / level[0]); Check(false, "FRAME 0 is not the sound of here"); }
    // A sound that wanders over a recording starts somewhere else there than alone, and a third of a second says little about it: then three seconds.
    if (Far(2, 3, 1.5)) for (int way = 2; way < 4; ++way) { Rig g(Sound(way == 3 ? j : i)); g.e->Set(HostIndex(0, FRAME), 1); if (way == 2) g.Go(to); g.Play(20); Key(*g.e, 45, 100); Key(*g.e, 60, 100); level[way] = Rms(g.Play(12000)); }
    if (Far(2, 3, 1.5)) { printf("%s, %.2f: ", kPresets[j].name, level[2] / level[3]); Check(false, "FRAME 1 is not as loud as the sound of there"); }
  }
  // Away and back again: everything is as it was set, also what was changed on the way.
  {
    Values h = Sound(3); Rig g(h); There t; SoundThere(&t, 9); g.Go(t);
    g.e->Set(HostIndex(0, FRAME), .6f); Key(*g.e, 50, 90); g.Play(200); g.e->Set(FILTER_FREQ, .123f); h[FILTER_FREQ] = .123f; g.Play(200); h[HostIndex(0, FRAME)] = .6f;
    bool same = true; for (int i = 0; i < kNumHost; ++i) same &= g.e->Get(i) == h[i];
    g.e->SetAway(nullptr); for (int i = 0; i < kNumHost; ++i) same &= g.e->Get(i) == h[i];
    Check(same, "the values of here have moved"); Check(Rms(g.Play(200)) > 1e-4, "silent after the way back");
  }
  // A hand on a knob.
  for (int n = 0; n < 2000; ++n) {
    const int p = rand() % NUM_PARAMS; const ParamInfo& q = kParams[p]; if (IsStepped(q.kind)) continue;
    float a = q.min + R() * (q.max - q.min), b = q.min + R() * (q.max - q.min), to = q.min + R() * (q.max - q.min); const float x = n % 7 ? R() : n % 2;
    TurnBetween(p, to, x, &a, &b);
    if (fabsf(Between(p, a, b, x) - to) > 2e-3f * (q.max - q.min)) { printf("%s at %.3f: ", q.symbol, x); Check(false, "the knob does not follow the hand"); break; }
    if (a < q.min || a > q.max || b < q.min || b > q.max) { Check(false, "out of range"); break; }
  }
  // As text.
  for (int n = 0; n < 6; ++n) {
    There t, u; Bank b; if (n < 4) { t.whole = true; t.name[kNumParts] = "My setup 1"; LoadSetup(1 + n, t.v, &b); for (int k = 0; k < kNumParts; ++k) t.pattern[k] = b.Get(0, k); } else { SoundThere(&t, n); t.parts = 5; t.name[0] = "A"; t.name[2] = "Two words"; }
    bool same = ReadThere(WriteThere(t), &u) && u.whole == t.whole && u.parts == t.parts;
    for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); if (!StaysHere(p) || p == VOICE_TOTAL || p >= FRAME) same &= fabsf(t.v[i] - u.v[i]) <= 1e-5f * (kParams[p].max - kParams[p].min); }
    for (int k = 0; k <= kNumParts; ++k) same &= t.name[k] == u.name[k];
    for (int k = 0; k < kNumParts; ++k) same &= WritePattern(t.pattern[k]) == WritePattern(u.pattern[k]);
    Check(same, "the other end is not the same after saving");
  }
  { There t; Check(WriteThere(t).empty() && !ReadThere("", &t) && !ReadThere("nonsense", &t) && !ReadThere("#there 1\n#name 0 x", &t), "reads what is nothing"); }
  // The matrix: a line of there that opens another line finds it again, wherever it has gone. What moves FRAME stays with here.
  {
    static Frames f; static float here[kNumParts][NUM_PARAMS]; static PartPattern bank[kNumPatterns * kNumParts]; static There t;
    const Values h = Normal(); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); if (IsPartParam(p) || !k) here[k][p] = h[i]; t.v[i] = h[i]; }
    t.whole = true;
    const auto To = [](int p) { for (int i = 0; i < kNumDestinations; ++i) if (kDestinations[i].param == p) return float(i); return 0.0f; };
    const auto Line = [&](float* q, int slot, int from, float to, float depth) { q[SlotParam(slot)] = float(from); q[SlotParam(slot) + 1] = to; q[SlotParam(slot) + 2] = depth; };
    Line(here[0], 0, SRC_LFO1, To(FILTER_RESO), .5f); Line(here[0], 1, SRC_WHEEL, To(FRAME), .8f); Line(here[0], 5, SRC_LFO2, float(LineDestination(1)), .3f);
    float there[NUM_PARAMS]; std::copy(here[0], here[0] + NUM_PARAMS, there); for (int i = 0; i < kNumSlots; ++i) Line(there, i, 0, 0, 0);
    Line(there, 0, SRC_LFO3, To(FILTER_FREQ), .4f); Line(there, 7, SRC_WHEEL, float(LineDestination(0)), 1); Line(there, 3, SRC_LFO1, To(FILTER_RESO), -.5f);
    for (int p = 0; p < NUM_PARAMS; ++p) t.v[HostIndex(0, p)] = there[p];
    f.Begin(&t); f.Update(here[0], bank); static float q0[NUM_PARAMS], q1[NUM_PARAMS];
    f.Sides(0, 1, q0, q1); int cut = -1; for (int i = 0; i < kNumSlots; ++i) if (q0[SlotParam(i)] == SRC_LFO3) cut = i;
    bool opens = false; for (int i = 0; i < kNumSlots; ++i) opens |= q0[SlotParam(i)] == SRC_WHEEL && cut >= 0 && q0[SlotParam(i) + 1] == LineDestination(cut) && q0[SlotParam(i) + 2] == 1;
    Check(cut > 0 && opens, "a line that opens another has lost it");
    Check(q0[SlotParam(0) + 2] == -.5f && q0[SlotParam(1) + 2] == .8f && q0[SlotParam(5) + 2] == .3f, "depths at the other end");
    f.Sides(0, .5f, q0, q1); Check(fabsf(q0[SlotParam(0) + 2]) < 1e-6f && fabsf(q0[SlotParam(cut) + 2] - .2f) < 1e-6f, "depths in the middle");
  }
  // The filter in front of DRIVE: one inside opens it with AMOUNT, closes one before the other opens, and two insides have one each.
  {
    static Frames f; static float here[kNumParts][NUM_PARAMS], q0[NUM_PARAMS], q1[NUM_PARAMS]; static PartPattern bank[kNumPatterns * kNumParts]; static There t;
    const Values h = Normal(); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); if (IsPartParam(p) || !k) here[k][p] = h[i]; t.v[i] = h[i]; }
    t.whole = true;
    const auto Is = [&](const float* q, int type, float amount, float move) { return q[VFX_TYPE] == type && fabsf(q[VFX_AMOUNT] - amount) < 1e-5f && fabsf(q[VFX_MOVE] - move) < 1e-5f; };
    const auto Pair = [&](int ta, int tb, int model) { here[0][VFX_TYPE] = ta; here[0][VFX_AMOUNT] = .6f; here[0][VFX_MOVE] = .2f; t.v[HostIndex(0, VFX_TYPE)] = tb; t.v[HostIndex(0, VFX_AMOUNT)] = .8f; t.v[HostIndex(0, VFX_MOVE)] = .9f; t.v[HostIndex(0, OSC_A_MODEL)] = model; f.Begin(&t); f.Update(here[0], bank); };
    const int same = int(here[0][OSC_A_MODEL]);
    Pair(VFX_OFF, VFX_MOUTH, same); bool ok = !f.Sides(0, 0, q0, q1) && q0[VFX_TYPE] == VFX_OFF; f.Sides(0, .25f, q0, q1); ok &= Is(q0, VFX_MOUTH, .2f, .9f); f.Sides(0, 1, q0, q1); ok &= Is(q0, VFX_MOUTH, .8f, .9f); Check(ok, "a filter that comes");
    Pair(VFX_CLIMB, VFX_MOUTH, same); f.Sides(0, .25f, q0, q1); ok = Is(q0, VFX_CLIMB, .3f, .2f); f.Sides(0, .5f, q0, q1); ok &= q0[VFX_AMOUNT] == 0; f.Sides(0, .75f, q0, q1); ok &= Is(q0, VFX_MOUTH, .4f, .9f); Check(ok, "from CLIMB to MOUTH");
    Pair(VFX_CLIMB, VFX_CLIMB, same); f.Sides(0, .5f, q0, q1); Check(Is(q0, VFX_CLIMB, .7f, .55f), "the same filter glides");
    Pair(VFX_CLIMB, VFX_MOUTH, same + 1); ok = f.Sides(0, .5f, q0, q1); Check(ok && Is(q0, VFX_CLIMB, .6f, .2f) && Is(q1, VFX_MOUTH, .8f, .9f), "two insides have a filter each");
  }
  // The wheel moves FRAME, and a step has its own place.
  {
    Values h = Sound(1); h[HostIndex(0, SLOT1_SRC)] = SRC_WHEEL; for (int i = 0; i < kNumDestinations; ++i) if (kDestinations[i].param == FRAME) h[HostIndex(0, SLOT1_DST)] = float(i); h[HostIndex(0, SLOT1_AMT)] = 1;
    Rig g(h); There t; SoundThere(&t, 7); g.Go(t); g.Play(50); Check(g.e->frame() == 0, "moves by itself");
    const uint8_t m[3] = { 0xb0, 1, 127 }; g.e->Midi(m, 3); g.Play(4000); Check(g.e->frame() == 1, "the wheel does not move FRAME all the way"); Check(IsLockable(FRAME) && !IsLockable(FRAME_STEPS), "locks");
  }
  // TUNING. C minor to E minor, by way of the keys between them: every note is in the key of the moment. AS BEFORE plays what was written.
  {
    int part, p; FromHost(HostIndex(0, FRAME_TUNING), &part, &p);
    Check(HostIndex(0, FRAME_TUNING) == kTuningAt && p == FRAME_TUNING && !IsPartParam(p) && !IsLockable(p) && Engine().Get(kTuningAt) == TUNING_IN_KEY && MissingOf(0, p) == TUNING_AS_BEFORE, "the parameter TUNING");
    Values v = Normal(); Bank none; v[HostIndex(0, FRAME_TUNING)] = TUNING_TAPE; std::string s = WriteSetup(v.data(), none, Waves(), StationList()); Values w(kNumHost); Bank b2;
    Check(ReadSetup(s, w.data(), &b2) && w[kTuningAt] == TUNING_TAPE, "a setup does not keep TUNING");
    v[kTuningAt] = TUNING_IN_KEY; s = WriteSetup(v.data(), none, Waves(), StationList()); Check(ReadSetup(s, w.data(), &b2) && w[kTuningAt] == TUNING_IN_KEY, "a setup does not keep IN KEY");
    const size_t name = s.find("FRAME_TUNING"), at = s.rfind('\n', name) + 1; Check(name != std::string::npos, "it has no name in the file"); s.erase(at, s.find('\n', at) + 1 - at); Check(ReadSetup(s, w.data(), &b2) && w[kTuningAt] == TUNING_AS_BEFORE, "an old setup is not as before");
    const int c[8] = { 0, 2, 3, 5, 7, 8, 10, 12 }, e[8] = { 4, 6, 7, 9, 11, 12, 14, 16 }; int out[3] = {}, count[3] = {};
    for (int way = 0; way < 3; ++way) {
      Values h = Normal(); h[SEQ_CLOCK] = 1; h[SEQ_PLAY] = 1; h[kTuningAt] = way; h[HostIndex(0, FRAME)] = .5f;
      static PartPattern q[2]; for (int j = 0; j < 2; ++j) { q[j] = PartPattern(); q[j].length = 16; for (int i = 0; i < 16; ++i) { q[j].step[i].bits = 7; q[j].step[i].note = (signed char)(j ? e : c)[(i * 3 + i / 8) % 8]; } }
      Rig g(h); g.e->SetPattern(0, 0, q[0]); There t; t.whole = true; std::copy(h.begin(), h.end(), t.v); t.pattern[0] = q[1]; g.Go(t);
      static int* o; static int* n; o = &out[way]; n = &count[way]; g.e->watch = [](int part, int id, float pitch, float, int layers) { if (layers > 0 && id >= 0 && !part) { ++*n; const int k = (int(lrintf(pitch)) % 12 + 12) % 12; *o += fabsf(pitch - roundf(pitch)) > .01f || !((1 << k) & 0x6b5); } };
      g.Play(16000); g.e->watch = nullptr;
    }
    printf("TUNING in the middle, notes outside the key between the two: in key %d of %d, as before %d of %d\n", out[0], count[0], out[2], count[2]);
    Check(count[0] > 8 && count[0] == count[2] && !out[0] && out[2], "notes on the way");
  }
  // Who has a pitch: SHOAL and the pianos, and neither the drums nor the radios. Each end for itself.
  {
    static Frames f; static float here[kNumParts][NUM_PARAMS]; static PartPattern bank[kNumPatterns * kNumParts]; static There t; bool ok = true;
    const Values h = Normal(); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); if (IsPartParam(p) || !k) here[k][p] = h[i]; t.v[i] = h[i]; }
    t.whole = true; here[0][MUL_A] = 1; here[0][MUL_B] = 0; t.v[HostIndex(0, MUL_A)] = 1; t.v[HostIndex(0, MUL_B)] = 0;
    for (int a = 0; a < 8; ++a) for (int b = 0; b < 8; ++b) { here[0][OSC_A_RADIO] = a; t.v[HostIndex(0, OSC_A_RADIO)] = b; f.Begin(&t); f.Update(here[0], bank); const auto Sings = [](int r) { return r != 1 && r != 2 && r != PIANO_DRUMS; }; ok &= f.Pitched(0, 0) == Sings(a) && f.Pitched(0, 1) == Sings(b); }
    Check(ok, "who has a pitch");
  }
  // The factory setups with two ends: every line makes sense, a file keeps both ends, the wheel goes all the way, and the ends are about as loud as each other.
  for (int i = NumSetups() - kNumMorphs; i < NumSetups(); ++i) {
    Values h(kNumHost), g(kNumHost); Bank b, c; There t, u; const int m = i - (NumSetups() - kNumMorphs); Check(LoadMorph(m, h.data(), &b, &t), "a line of a morph makes no sense"); LoadSetup(i, g.data(), &c, &u);
    const std::string text = WriteSetup(h.data(), b, Waves(), StationList()) + WriteThere(t); Check(g == h && text == WriteSetup(g.data(), c, Waves(), StationList()) + WriteThere(u), "LoadSetup does not find the morph");
    Bank d; Check(ReadSetup(text, g.data(), &d) && ReadThere(ThereIn(text), &u) && WriteSetup(g.data(), d, Waves(), StationList()) + WriteThere(u) == text, "a morph is not kept in a file");
    for (const float* q : std::initializer_list<const float*>{ h.data(), t.v }) { int n = 0; for (int k = 0; k < kNumParts; ++k) n += int(q[HostIndex(k, VOICE_COUNT)]); Check(n <= kNumVoices, "a morph has too many voices"); }
    Rig r(h); for (int k = 0; k < kNumParts; ++k) r.e->SetPattern(0, k, b.Get(0, k)); r.Go(t); double level[2], top = 0;
    for (int end = 0; end < 2; ++end) { const uint8_t w[3] = { 0xb0, 1, uint8_t(end ? 127 : 0) }; r.e->Midi(w, 3); r.Play(12000); const auto x = r.Play(40000); level[end] = Rms(x); for (float v : x) top = std::max(top, double(fabsf(v))); }
    const double by = 20 * log10(level[1] / level[0]); printf("  %-26s %5.1f dB, the other end %+.1f dB, peak %.2f, keys %d > %d\n", MorphName(m), 20 * log10(level[0]), by, top, r.a->frames.key(0), r.a->frames.key(1));
    Check(r.e->frame() == 1 && fabs(by) < 6 && top < .98 && level[0] > .02, "a morph is not in balance");
  }
  // Patterns go over, or stay.
  for (int stay = 0; stay < 2; ++stay) {
    Values h[2]; Bank b[2]; for (int s = 0; s < 2; ++s) { h[s] = Values(kNumHost); LoadSetup(Named(s ? "Parameter locks" : "Keys and drum kit"), h[s].data(), &b[s]); h[s][SEQ_CLOCK] = 1; h[s][SEQ_PLAY] = s ? 0 : 1; }
    There t; t.whole = true; std::copy(h[1].begin(), h[1].end(), t.v); for (int k = 0; k < kNumParts; ++k) t.pattern[k] = b[1].Get(0, k);
    static int notes[3]; std::vector<int> got[3];
    for (int way = 0; way < 3; ++way) {      // here, there, and there by FRAME
      Rig g(h[way == 1]); g.e->Set(SEQ_PLAY, 1); for (int k = 0; k < kNumParts; ++k) g.e->SetPattern(0, k, b[way == 1].Get(0, k));
      if (way == 2) { g.e->Set(HostIndex(0, FRAME), 1); g.e->Set(HostIndex(0, FRAME_STEPS), !stay); g.Go(t); }
      static std::vector<int>* to; to = &got[way]; g.e->watch = [](int part, int id, float pitch, float, int layers) { if (layers > 0 && id >= 0) to->push_back(part * 1000 + int(pitch)); };
      g.Play(16000); g.e->watch = nullptr; (void)notes;
    }
    Check(!got[0].empty() && got[0] != got[1] && got[2] == got[stay ? 0 : 1], stay ? "the steps do not stay" : "the steps of there are not played");
  }
  // Chance settings, chance steps, FRAME thrown about, and everything changed on the way.
  for (int seed = 0; seed < (argc > 1 ? atoi(argv[1]) : 2); ++seed) {
    srand(100 + seed); static const WaveSet w = ReadyBanks(); static Engine e; static std::unique_ptr<Engine::Away> a; int wrong = 0;
    e.SetWaves(&w); e.SetPianos(&BuiltInPianos()); e.SetStations(&BuiltInStations());
    const auto Chance = [](PartPattern* p) { p->length = 1 + rand() % 64; p->rate = rand() % 8; for (int i = 0; i < p->length; ++i) { p->step[i].bits = (unsigned char)(rand() & 255); p->step[i].note = (signed char)(rand() % 48 - 24); p->step[i].velocity = R(); p->step[i].length = R() * 2; } for (int i = 0; i < 20; ++i) { const int to = rand() % 9 ? rand() % NUM_PARAMS : int(FRAME); if (IsLockable(to)) p->Put({ short(rand() % p->length), short(to), R(), 0, W_ALWAYS }); } };
    for (int n = 0; n < 25; ++n) {
      Values h[2]; Bank b[2];
      for (int s = 0; s < 2; ++s) {
        h[s].resize(kNumHost); if (R() < .4f) LoadSetup(1 + rand() % (NumSetups() - 1), h[s].data(), &b[s]);
        else { const float much = R(); for (int i = 0; i < kNumHost; ++i) { int k, p; FromHost(i, &k, &p); const ParamInfo& q = kParams[p]; h[s][i] = R() < much ? q.min + R() * (q.max - q.min) : DefaultOf(k, p); if (IsStepped(q.kind)) h[s][i] = roundf(h[s][i]); } }
        for (int k = 0; k < kNumParts; ++k) if (R() < .6f) { auto p = std::make_shared<PartPattern>(); Chance(p.get()); b[s].at[s ? 0 : rand() % 3][k] = p; }
        h[s][SEQ_PLAY] = 1;
      }
      static There t; t = There(); t.whole = rand() % 4; t.parts = t.whole ? 0 : 1 + rand() % 255; std::copy(h[1].begin(), h[1].end(), t.v); for (int k = 0; k < kNumParts; ++k) t.pattern[k] = b[1].Get(0, k);
      for (int i = 0; i < kNumHost; ++i) e.Set(i, h[0][i]);
      for (int i = 0; i < 3; ++i) for (int k = 0; k < kNumParts; ++k) e.SetPattern(i, k, b[0].Get(i, k));
      if (a && rand() % 3) { a->there = t; e.ThereChanged(); } else { std::unique_ptr<Engine::Away> next(rand() % 5 ? new Engine::Away : nullptr); if (next) next->there = t; e.SetAway(next.get()); a = std::move(next); }
      float l[kBlock], r[kBlock];
      for (int i = 0; i < 400; ++i) {
        if (!(rand() % 20)) e.Set(HostIndex(0, FRAME), rand() % 3 ? R() : float(rand() % 2));
        if (!(rand() % 15)) { const int to = rand() % kNumHost; int k, p; FromHost(to, &k, &p); const ParamInfo& q = kParams[p]; const float z = q.min + R() * (q.max - q.min); e.Set(to, IsStepped(q.kind) ? roundf(z) : z); }
        if (!(rand() % 100)) { PartPattern p; Chance(&p); e.SetPattern(rand() % 3, rand() % kNumParts, p); }
        if (!(rand() % 30)) { const uint8_t m[3] = { uint8_t((rand() % 2 ? 0x90 : rand() % 2 ? 0x80 : 0xb0) | rand() % 8), uint8_t(rand() % 128), uint8_t(rand() % 128) }; e.Midi(m, 3); }
        e.Render(l, r); for (int j = 0; j < kBlock; ++j) wrong += !std::isfinite(l[j]) || !std::isfinite(r[j]);
      }
    }
    Check(!wrong, "not a number");
  }
  if (!bad) printf("frames: all right\n");
  return bad != 0;
}
