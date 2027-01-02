// CRUMPLE, a step's own depth for a line of the matrix, NOTE HIT of RADIO, and that steps of older songs still mean what they meant.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#define private public
#include "core/engine.h"
#undef private
#include "core/presets.h"
#include "core/radio.h"
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-76s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
struct Rig {
  Engine e; float l[kBlock], r[kBlock];
  void Set(int p, float v, int part = 0) { e.Set(HostIndex(part, p), v); }
  void Run(int blocks) { while (blocks--) e.Render(l, r); }
  Voice& Last() { const auto& p = e.part_[0]; return e.voice_[p.first + std::max(0, p.last)]; }
};
int main() {
  { bool same = true;                                         // earlier: round(place * 27) for a source, round(place * 2) for PLAYS
    for (int i = 0; i <= 100000; ++i) { const float place = i * .00001f; const bool is_new = abs(i - 1852) < 2; if (!is_new) same &= LockedValue(OSC_A_TIMBRE_SRC, place) == roundf(place * 27); if (abs(i - 25000) > 2) same &= LockedValue(OSC_A_PLAYS, place) == roundf(place * 2); }
    Check("the sources and PLAYS in the steps of older songs are the same", same);
    bool back = true;
    for (int p : { int(OSC_A_TIMBRE_SRC), int(OSC_B_PLAYS), int(OSC_A_MODEL), int(BODY_TYPE), int(AMP_TYPE) }) for (int i = 0; i <= int(TopOf(p)); ++i) {
      PartPattern a, b; a.Put({ 3, short(p), PlaceOf(p, float(i)), 0, W_ALWAYS }); if (!ReadPattern(WritePattern(a), &b)) back = false; else back &= LockedValue(p, b.lock[0].value) == i;
    }
    Check("every choice comes back from a saved step, the new ones too", back); }
  { float gaps[2] = { 0, 0 }, big = 0; bool range = true, first = true;
    for (int hard = 0; hard < 2; ++hard) for (int n = 0; n < 200; ++n) { Crumple c; c.Init(n); float last = 0; int count = 0; for (int i = 0; i < 800; ++i) { const float v = c.Next(i == 0, hard ? 1 : .2f); range &= v >= 0 && v <= 1; if (!i) first &= v == 1; if (v > last) ++count; last = v; big += v / 800 / 400; } gaps[hard] += count / 200.0f; }
    printf("  creases in 200 ms: %.1f soft, %.1f hard, %.0f %% open on average\n", gaps[0], gaps[1], 100 * big);
    Check("CRUMPLE: 0 to 1, a full crease at the start, more of them when hit harder", range && first && gaps[1] > 1.3f * gaps[0] && gaps[0] > 5);
    Crumple a, b; a.Init(1); b.Init(1); float differ = 0; a.Next(true, 1); b.Next(true, 1); for (int i = 0; i < 400; ++i) a.Next(false, 1); for (int i = 0; i < 200; ++i) { const bool s = i == 0; differ += fabsf(a.Next(s, 1) - b.Next(s, 1)); } Check("no two notes are the same", differ > 5); }
  { Rig g; g.Set(SEQ_CLOCK, 1); g.Set(SEQ_PLAY, 1); g.Set(VOICE_MODE, 2); g.Set(ENV1_TIME4, .9f); PartPattern& p = g.e.pattern(0, 0); p.length = 4; p.rate = 7;
    for (int s = 0; s < 4; ++s) p.step[s].bits = T_ALL;
    g.Set(SLOT1_SRC, SRC_VELOCITY); g.Set(SLOT1_DST, 1); g.Set(SLOT1_AMT, .2f);
    p.Put({ 1, SLOT1_AMT, .9f, 0, W_ALWAYS }); p.Put({ 2, SLOT1_AMT, .1f, 0, W_ALWAYS });
    const int step = int(.125 * 4000); float seen[4];
    for (int s = 0; s < 4; ++s) { const uint32_t was = g.e.clock_; for (int i = 0; i < step + 40 && g.e.clock_ == was; ++i) g.Run(1); seen[s] = g.Last().depth_[0]; g.Run(20); }
    printf("  depth in the first moment of steps 1 to 4: %.2f %.2f %.2f %.2f\n", seen[0], seen[1], seen[2], seen[3]);
    Check("a step's own depth of a line is there from the first moment, and gone after it", fabsf(seen[0] - .2f) < .01f && fabsf(seen[1] - .8f) < .01f && fabsf(seen[2] + .8f) < .01f && fabsf(seen[3] - .2f) < .01f && g.e.part_[0].shared.matrix.row[0].depth == .2f);
    Check("the knob stays", g.e.Get(HostIndex(0, SLOT1_AMT)) == .2f); }
  { const StationSet& s = BuiltInStations(SET_53); int louder = 0, all = 0;
    for (int i : { int(W_CRINKLE), int(W_CLOTH), int(W_PAPER) }) for (float at = .02f; at < 1; at += .04f) { const float f = NearestHit(s.at[i], at); const int n = int(f * s.at[i].length) + 96; auto E = [&](int from, int count) { double q = 1; for (int j = from; j < from + count; ++j) if (j >= 0 && j < s.at[i].length) q += double(s.at[i].data[j]) * s.at[i].data[j]; return q / count; }; ++all; louder += E(n, 960) > 4 * E(n - 960, 960) && fabsf(f - at) * s.at[i].length <= 24100; }
    printf("  NOTE, HIT: %d of %d starts are 6 dB louder than what was before\n", louder, all); Check("RADIO finds a hit near START", louder > .9f * all);
    int16_t flat[2000]; for (int i = 0; i < 2000; ++i) flat[i] = 1000; const StationSet::Station steady = { flat, 2000, {} }, none = { flat, 0 }, one = { flat, 1 }; Check("a steady, empty or tiny recording does no harm", NearestHit(steady, .5f) >= 0 && NearestHit(steady, 1) <= 1 && NearestHit(none, .5f) == .5f && NearestHit(one, 1) == 1); }
  { std::vector<float> h(kNumHost); Bank bank; int i = 1; while (i < NumSetups() && strcmp(SetupName(i), "Rubber and paper")) ++i; LoadSetup(i, h.data(), &bank);
    const int length[4] = { 16, 13, 16, 11 }; bool ok = i < NumSetups() && h[SEQ_TEMPO] == 86; for (int k = 0; k < 4; ++k) ok &= bank.Get(0, k).length == length[k] && bank.Get(0, k).num_locks > 0; Check("the setup has its four patterns", ok); }
  printf("%d failures\n", fails); return fails != 0;
}
