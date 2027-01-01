// Timing and logic of the sequencer, without sound. Prints notes and counts failures.
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "core/sequencer.h"
using namespace xxl;
struct Note { double on, off; float pitch, vel; int offset, key; };
struct Log : NoteSink {
  double now = 0; std::vector<Note> n; int stray = 0;
  int SeqOn(int part, int offset, int key, float pitch, float v) override { n.push_back({ now, -1, pitch, v, offset, key }); return part + offset; }
  void SeqOff(int, int key) override { for (size_t i = n.size(); i--;) if (n[i].key == key && n[i].off < 0) { n[i].off = now; return; } ++stray; }
};
static int fails = 0;
static void Check(const char* what, bool ok) { printf("%-66s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
struct Rig {
  float p[NUM_PARAMS]; Sequencer s; Log log; double bpm = 120; int held = 0; float key = -1;
  Rig(int mode) { for (int i = 0; i < NUM_PARAMS; ++i) p[i] = kParams[i].def; p[SEQ_MODE] = mode; s.Init(0); }
  void Run(double from, double beats, bool run = true) {
    const double d = bpm / 60 * 12 / 48000; const long n = lround(beats / d);
    for (long i = 0; i < n; ++i) { log.now = from + i * d; s.Process(p, run, log.now, d, held, key, &log); }
  }
  float& Step(int i, int what) { return p[STEP1_ON + (i - 1) * kStepStride + what]; }
};
enum { ON, NOTE, VEL, GATE, CHANCE, BRANCH };
int main() {
  const double tick = 120.0 / 60 * 12 / 48000;
  { Rig r(1); for (int i = 1; i <= 16; ++i) { r.Step(i, ON) = 1; r.Step(i, NOTE) = i; }
    r.Run(0, 8); bool ok = r.log.n.size() == 32, len = true;
    for (size_t i = 0; i < r.log.n.size(); ++i) { const Note& n = r.log.n[i]; ok &= n.on - i * .25 >= -1e-9 && n.on - i * .25 < tick * 1.01 && n.pitch == 48 + 1 + int(i) % 16; if (i < 31) len &= fabs(n.off - n.on - .25 * .525) < tick * 2.01; }
    Check("steps: 32 sixteenths in 8 beats, on time, right pitch", ok); Check("steps: 50 % length", len);
    r.Run(8, .1, false); bool all = true; for (auto& n : r.log.n) all &= n.off >= 0; Check("stop releases every note", all && !r.log.stray);
    r.log.n.clear(); r.Run(4, 2); r.Run(4, 2); Check("a 2-beat song loop plays 8 + 8 notes from the right step", r.log.n.size() == 16 && r.log.n[8].pitch == 49 && r.log.n[0].pitch == 49);
    r.log.n.clear(); r.Run(9, 0.01, false); r.Run(8.12, .3); Check("start in the middle of a step waits for the next one", r.log.n.size() == 1 && r.log.n[0].pitch == 50); }
  { Rig r(1); r.p[SEQ_LENGTH] = 3; r.p[SEQ_SWING] = 1; for (int i = 1; i <= 3; ++i) { r.Step(i, ON) = 1; r.Step(i, NOTE) = i; } r.Run(-1, 2);
    bool ok = r.log.n.size() == 8; for (int i = 0; ok && i < 8; ++i) { const double want = -1 + .25 * i + (i & 1 ? .125 : 0); ok &= fabs(r.log.n[i].on - want) < tick * 1.01; }
    Check("swing 100 % moves every second step half a step, also before bar 1", ok); }
  { Rig r(1); r.Step(1, ON) = r.Step(2, ON) = r.Step(3, ON) = 1; r.Step(1, GATE) = r.Step(2, GATE) = 1; r.Step(3, NOTE) = 5; r.Run(0, 2);
    Check("tie: same note goes on, next pitch overlaps (legato)", r.log.n.size() == 2 && fabs(r.log.n[1].on - .5) < 2 * tick && r.log.n[0].off >= r.log.n[1].on); }
  { Rig r(1); r.p[SEQ_LENGTH] = 1; r.Step(1, ON) = 1; r.Step(1, CHANCE) = .3f; r.Step(1, BRANCH) = 1; r.Run(0, 2000); int up = 0; for (auto& n : r.log.n) up += n.pitch == 60;
    printf("  branch at 30 %%: %d of %zu\n", up, r.log.n.size()); Check("branch chance", r.log.n.size() == 8000 && fabs(up / 8000. - .3) < .02);
    for (int b = 0; b < 7; ++b) { Rig q(1); q.p[SEQ_LENGTH] = 4; q.Step(1, ON) = 1; q.Step(1, CHANCE) = 1; q.Step(1, BRANCH) = b; q.Run(0, 1); q.Run(1, .01, false);
      printf("  branch to %d:", b); for (auto& n : q.log.n) printf(" [%.3f-%.3f p%.0f v%.2f]", n.on, n.off, n.pitch, n.vel); puts(""); } }
  { Rig r(1); r.Step(1, ON) = 1; r.p[SEQ_KEYS] = 2; r.Run(0, 4); Check("hold: silent without a key", r.log.n.empty()); r.held = 1; r.key = 64; r.Run(4, 4); Check("hold: plays from the key", r.log.n.size() == 1 && r.log.n[0].pitch == 64); }
  for (int model = 0; model < 7; ++model) {
    Rig r(2); r.p[RND_GATES] = model; r.p[RND_LINES] = 3; r.Run(0, 400);
    int c[3] = { 0 }; double worst = 0; bool scale = true, fin = true; float lo = 999, hi = 0;
    for (auto& n : r.log.n) { const int l = n.key / 128 - 1; ++c[l]; if (l == 2) { double e = fmod(n.on + .125, .25) - .125; worst = std::max(worst, fabs(e)); }
      const int pc = ((int(lrintf(n.pitch)) % 12) + 12) % 12; scale &= std::set<int>{ 0, 2, 3, 5, 7, 8, 10 }.count(pc) > 0; fin &= std::isfinite(n.pitch); lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    printf("  gate model %d: notes %d %d %d, clock line off by at most %.4f beats, pitch %.1f..%.1f\n", model, c[0], c[1], c[2], worst, lo, hi);
    Check("random: line 3 on every sixteenth, notes in C minor", abs(c[2] - 1600) <= 1 && worst < 3 * tick && fin && scale);
    if (model == 0) Check("random: coin sends each tick to line 1 or line 2", abs(c[0] + c[1] - 1600) <= 2 && abs(c[0] - 800) < 90);
  }
  { Rig r(2); r.p[RND_LINES] = 1; r.p[RND_DEJAVU] = .5f; r.p[SEQ_LENGTH] = 8; r.p[RND_GATES] = 0; r.Run(0, 40);
    auto bar = [&](double t) { std::string s; for (auto& n : r.log.n) if (n.on >= t - .01 && n.on < t + 1.99) { char b[32]; snprintf(b, 32, "%.0f:%.0f ", (n.on - t) * 4, n.pitch); s += b; } return s; };
    printf("  loop: %s\n", bar(8).c_str()); Check("deja vu in the middle repeats 8 gates", [&] { bool ok = true; auto g = [&](double t) { std::set<int> s; for (auto& n : r.log.n) if (n.on >= t - .01 && n.on < t + 1.99) s.insert(int(lround((n.on - t) * 4))); return s; }; for (int b = 2; b < 9; ++b) ok &= g(2 * b) == g(16); return ok && g(16).size() > 0; }()); }
  { Rig r(2); r.p[RND_JITTER] = 1; r.p[RND_LINES] = 3; r.Run(0, 400); int c = 0; double last = -1, mn = 9, mx = 0; for (auto& n : r.log.n) if (n.key / 128 == 3) { if (c++) { mn = std::min(mn, n.on - last); mx = std::max(mx, n.on - last); } last = n.on; }
    printf("  full jitter: %d clock notes, gaps %.3f..%.3f beats\n", c, mn, mx); Check("jitter keeps the tempo on average", abs(c - 1600) < 12 && mx > .3); }
  { Rig r(2); r.p[RND_LINES] = 3; for (int i = 0; i < 40; ++i) r.Run(16, 4); int c = 0; double w = 0; for (auto& n : r.log.n) if (n.key / 128 == 3) { ++c; w = std::max(w, fabs(fmod(n.on + .125, .25) - .125)); }
    printf("  looped song: %d, off by %.4f\n", c, w); Check("random follows a looping song", c == 640 && w < 3 * tick); }
  { Rig r(3); r.p[DRUM_FILL1] = r.p[DRUM_FILL2] = r.p[DRUM_FILL3] = .55f; r.p[DRUM_X] = r.p[DRUM_Y] = 0; r.Run(0, 8); std::string g[2][3]; for (auto& b : g) for (auto& s : b) s = std::string(32, '.');
    for (auto& n : r.log.n) g[int((n.on + .001) / 4)][n.offset][int(lround(fmod(n.on, 4) * 8)) % 32] = n.vel > .9 ? 'X' : 'x';
    for (auto& s : g[0]) printf("  %s\n", s.c_str()); Check("drums: every bar the same without chaos", g[0][0] == g[1][0] && g[0][1] == g[1][1] && g[0][2] == g[1][2] && g[0][0] != std::string(32, '.'));
    Rig q(3); q.p[DRUM_FILL1] = q.p[DRUM_FILL2] = q.p[DRUM_FILL3] = 0; q.Run(0, 8); Check("drums: silent with the fills at zero", q.log.n.empty());
    Rig f(3); f.p[DRUM_X] = f.p[DRUM_Y] = 1; f.p[DRUM_CHAOS] = 1; f.p[DRUM_FILL1] = 1; f.Run(0, 64); printf("  corner of the map, full chaos: %zu hits\n", f.log.n.size()); }
  printf("%d failures\n", fails); return fails != 0;
}
