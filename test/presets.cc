// Preset files, file names, the folder, and the SEED button of the effects.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <clocale>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "core/curves.h"
#include "core/effects.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "core/zeroed.h"
#include "plugin/library.h"
using namespace xxl;
static int failures = 0;
static void Check(bool ok, const char* what) { if (!ok) ++failures; printf("%s %s\n", ok ? "ok  " : "FAIL", what); }
static float Rnd() { return rand() / float(RAND_MAX); }

// Seconds between the first echoes of a click, or the sound in a stretch of time.
struct Fx {
  Zeroed<Effects> e_; Effects& e; float p[NUM_PARAMS];
  Fx() : e_(1), e(e_[0]) { for (int i = 0; i < NUM_PARAMS; ++i) p[i] = kParams[i].def; p[FX_REVERB] = 0; p[FX_TIME_RND] = 0; p[FX_DRYWET] = 1; p[FX_FEEDBACK] = 0; e.Init(); }
  std::vector<float> Run(double seconds, int kind) {          // 0 silence, 1 click, 2 tone
    std::vector<float> out; static int t = 0;
    for (int b = 0; b < int(seconds * 4000); ++b) {
      float l[12], r[12];
      for (int i = 0; i < 12; ++i, ++t) l[i] = r[i] = kind == 2 ? .5f * sinf(t * .05f) : kind == 1 && b < 8 ? .8f * sinf(t * .5f) : 0;
      e.Process(p, -1, l, r, 12);
      out.insert(out.end(), l, l + 12);
    }
    return out;
  }
  double Level(double seconds) { double s = 0; const auto v = Run(seconds, 2); for (float x : v) s += x * x; return sqrt(s / v.size()); }
  double Echo() { Run(5, 0); const auto v = Run(3, 1); double top = 0; for (float x : v) top = std::max(top, double(fabsf(x))); for (size_t i = 0; i < v.size(); ++i) if (fabsf(v[i]) > .5 * top) return i / 48000.0; return -1; }
  void Press(double seconds) { p[FX_SEED] = 1; Run(seconds, 0); p[FX_SEED] = 0; }
};

int main() {
  setlocale(LC_ALL, "de_DE.UTF-8");
  std::vector<float> a(kNumHost), b(kNumHost), c(kNumHost);
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); const ParamInfo& q = kParams[p]; a[i] = q.min + Rnd() * (q.max - q.min); if (IsStepped(q.kind)) a[i] = roundf(a[i]); if (p == FX_SEED) a[i] = 0; b[i] = c[i] = DefaultOf(part, p); }
  auto random = [] { auto p = std::make_shared<PartPattern>(); p->length = 1 + rand() % 64; p->rate = rand() % 10;
    for (PatternStep& s : p->step) if (rand() % 3) { s.bits = rand() % 16; s.note = rand() % 97 - 48; s.when = rand() % W_ELSE; s.chord[rand() % 3] = rand() % 49 - 24; s.micro = rand() % 101 - 50; s.velocity = (rand() % 101) / 100.f; s.length = rand() % 9 ? .25f * (1 + rand() % 9) : float(kTie); s.cv[rand() % 2] = Rnd() * 2 - 1; }
    for (int i = 0; i < 300; ++i) { const int to = rand() % NUM_PARAMS; if (IsLockable(to)) p->Put({ short(rand() % 64), short(to), rand() % 9 ? Rnd() : -1, rand() % 2 ? 0 : Rnd(), (unsigned char)(rand() % 3 ? 0 : rand() % kNumWhens) }); }
    return p; };
  Bank bank, back;
  for (int i = 0; i < 20; ++i) bank.at[rand() % kNumPatterns][rand() % kNumParts] = random();
  // What belonged to the sequencer before 0.11 is not written down any more.
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (p == SEQ_MODE || p == KEYS_CHANCE || (p >= STEP1_ON && p <= STEP16_BRANCH) || (p >= STEP1_CV1 && p < SLOT17_SRC)) a[i] = DefaultOf(part, p); }
  const std::string setup = WriteSetup(a.data(), bank);
  bool same = ReadSetup(setup, b.data(), &back);
  for (int i = 0; i < kNumHost; ++i) same = same && fabsf(a[i] - b[i]) < 2e-7f * (1 + fabsf(a[i]));
  Check(same, "a setup comes back as it was");
  Check(WriteSetup(b.data(), back) == setup, "writing it again gives the same file");
  const std::string sound = WriteSound(a.data(), 2);
  Check(ReadSound(sound, 4, c.data()), "a sound of part 3 is read into part 5");
  same = true; bool others = true;
  for (int i = 0; i < kNumHost; ++i) {
    int part, p; FromHost(i, &part, &p);
    if (part == 4 && (p < kNumOld || (p >= kNumMain && p < SEQ_BRANCH) || (p >= SLOT17_SRC && p < CHAIN_FOR) || p >= LFO1_RATE) && p != VOICE_COUNT) same = same && fabsf(c[i] - a[HostIndex(2, p)]) < 2e-7f * (1 + fabsf(c[i]));
    else others = others && c[i] == DefaultOf(part, p);
  }
  Check(same && others, "only the sound of part 5 has changed");
  const std::vector<float> before = b;
  Check(!ReadSetup(setup.substr(0, setup.size() / 2), b.data(), &back) && !ReadSetup("", b.data(), &back) && !ReadSetup(sound, b.data(), &back) && !ReadSound(setup, 0, b.data()) && b == before, "half a file, no file and the wrong kind change nothing");
  Check(ReadSound("#own 1 x\r\nXXL Synth sound 1\r\nNEW_KNOB 0.5\r\nFILTER_FREQ 7\r\nend\r\n", 0, b.data()) && b[FILTER_FREQ] == 1, "unknown lines are skipped, values are kept in range");
  for (int k = 0; k < 20000; ++k) { std::string s = k % 2 ? setup.substr(0, 2000) + "end\n" : sound; for (int n = 0; n < 4; ++n) s[rand() % s.size()] = char(rand()); ReadSound(s, k % 8, b.data()); if (k % 100 == 1) ReadSetup(s, b.data(), &back); }
  same = true; for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); same = same && b[i] >= kParams[p].min && b[i] <= kParams[p].max; }
  Check(same, "damaged files never give values out of range");
  Check(CleanName(" a/b:c ") == "abc" && CleanName("con") == "con 1" && CleanName("COM1") == "COM 1" && CleanName("../..").empty() && CleanName("B\xc3\xb8" "rk") == "Brk" && CleanName("123456789012345678901234").size() == 20, "file names");

  std::string text;
  { const std::string title = "Ambrosia sound 1", old = "XXL Synth" + sound.substr(8);
    std::vector<float> x(b), y(b);
    Check(!sound.compare(0, title.size(), title) && ReadSound(sound, 0, x.data()) && ReadSound(old, 0, y.data()) && x == y, "sounds saved as XXL Synth open");
    Check(!ReadSound("XXL Synth sound 2\nend\n", 0, y.data()) && !ReadSound("XXL Synth\nend\n", 0, y.data()) && x == y, "but not those of another kind"); }
  { namespace fs = std::filesystem;
    const fs::path base = fs::temp_directory_path() / "xxl-adopt"; fs::remove_all(base);
    const std::string from = (base / "XXL Synth").u8string(), to = (base / "Ambrosia").u8string();
    Check(library::Adopt(from, to) == to && !fs::exists(to), "no old folder: nothing is made");
    fs::create_directories(base / "XXL Synth/Sounds"); { std::ofstream f(base / "XXL Synth/Sounds/one.xxlsound"); f << "1"; }
    Check(library::Adopt(from, to) == to && fs::exists(base / "Ambrosia/Sounds/one.xxlsound") && fs::exists(base / "XXL Synth/Sounds/one.xxlsound"), "old presets are copied, and stay");
    { std::ofstream f(base / "XXL Synth/Sounds/two.xxlsound"); f << "2"; }
    Check(library::Adopt(from, to) == to && !fs::exists(base / "Ambrosia/Sounds/two.xxlsound"), "only once");
    const fs::path test = base / "Ambrosia Test";
    auto Put = [](const fs::path& f, const char* t) { fs::create_directories(f.parent_path()); std::ofstream(f) << t; };
    auto Has = [](const fs::path& f, const char* t) { std::ifstream i(f); std::string s((std::istreambuf_iterator<char>(i)), std::istreambuf_iterator<char>()); return s == t; };
    Put(test / "Sounds/one.ambsound", "1"); Put(test / "Sounds/mine.ambsound", "new"); Put(test / "Setups/song.ambsetup", "changed"); Put(test / "Last session.ambsetup", "left");
    Put(base / "Ambrosia/Sounds/one.ambsound", "1"); Put(base / "Ambrosia/Setups/song.ambsetup", "before");
    library::Bring(test.u8string(), to);
    Check(Has(base / "Ambrosia/Sounds/mine.ambsound", "new") && Has(base / "Ambrosia/Setups/song.ambsetup", "before") && Has(base / "Ambrosia/Setups/song (test).ambsetup", "changed")
      && Has(base / "Ambrosia/Setups/Ambrosia Test session.ambsetup", "left") && !fs::exists(base / "Ambrosia/Sounds/one (test).ambsound"), "presets of the test version come along, and replace nothing");
    fs::remove(base / "Ambrosia/Sounds/mine.ambsound"); library::Bring(test.u8string(), to);
    Check(!fs::exists(base / "Ambrosia/Sounds/mine.ambsound"), "but only once");
    fs::remove_all(base); }
  Check(library::List(library::SOUND).empty() && !library::Read(library::SOUND, "x", &text), "an empty folder");
  Check(library::Write(library::SOUND, "b one", "1") && library::Write(library::SOUND, "A two", "2") && library::Write(library::SOUND, "b one", "3"), "write");
  const auto names = library::List(library::SOUND);
  Check(names.size() == 2 && names[0] == "A two" && names[1] == "b one" && library::Read(library::SOUND, "b one", &text) && text == "3", "list and read, the .old file is not listed");
  { namespace fs = std::filesystem; const fs::path old = fs::u8path(library::Folder()) / "Sounds";
    { std::ofstream a(old / "c old.xxlsound"), b(old / "A two.xxlsound"); a << "4"; b << "5"; }
    const auto all = library::List(library::SOUND);
    Check(all.size() == 3 && all[2] == "c old" && library::Read(library::SOUND, "c old", &text) && text == "4" && library::Read(library::SOUND, "A two", &text) && text == "2", "files with the old ending are found, the newer one wins");
    { std::ofstream s(fs::u8path(library::Folder()) / "Last session.xxlsetup"); s << "old"; }
    Check(library::ReadSession(&text) && text == "old", "and the last session"); }
  Check(library::List(library::SETUP).empty() && library::WriteSession("s") && library::ReadSession(&text) && text == "s", "setups and the last session are kept apart");

  { Fx f; const double on = f.Level(3); f.Press(.1); f.Level(4); const double off = f.Level(2); f.p[FX_SEED] = 1; f.Level(.5); const double held = f.Level(.8); f.Level(1); f.p[FX_SEED] = 0; const double again = f.Level(3);
    printf("     grains: by themselves %.3f, after a tap %.4f, held %.3f, after a long press %.3f\n", on, off, held, again);
    Check(on > .02 && off < .1 * on && held > .02 && again > .02, "SEED plays grains while it is held"); }
  { Fx f; f.p[FX_SIZE] = 1; f.p[FX_DENSITY] = .3f; f.p[FX_TIME] = 0; f.Run(1, 0); const double free = f.Echo(); f.Press(.05); const double one = f.Echo();
    f.Press(.05); f.Run(.35, 0); f.Press(.05); const double two = f.Echo(); f.p[FX_SEED] = 1; f.Run(1.6, 0); f.p[FX_SEED] = 0; const double knob = f.Echo();
    printf("     delay: knob %.3f s, after one tap %.3f, after two taps 0.4 s apart %.3f, after a long press %.3f\n", free, one, two, knob);
    Check(fabs(one - free) < .01 && fabs(two - .2) < .01 && fabs(knob - free) < .01, "taps set the delay (DENSITY at 30 %: half the time), one tap changes nothing"); }
  // Curves: nothing outside the picture, whatever the settings are, and the names of the plain waves.
  { bool fits = true; Curve v; float window = 0; float q[NUM_PARAMS];
    for (int k = 0; k < 3000; ++k) {
      for (int i = 0; i < NUM_PARAMS; ++i) { const ParamInfo& n = kParams[i]; const int r = rand() % 4; q[i] = r == 0 ? n.min : r == 1 ? n.max : n.min + Rnd() * (n.max - n.min); if (IsStepped(n.kind)) q[i] = roundf(q[i]); }
      if (k % 2) DrawEnvelope(q + ENV1_TYPE, 29, &v, &window); else { DrawModulator(q + MOD1_RATE, 120, 29, &v, &window); WaveName(q + MOD1_RATE); }
      for (int x = 0; x < Curve::WIDTH; ++x) fits = fits && v.low[x] <= v.high[x] && v.high[x] < 29 && v.segment[x] < 6;
      if (k % 8 == 7) window = 0;
      fits = fits && v.seconds > 0 && v.key_up < Curve::WIDTH;
    }
    Check(fits, "curves stay inside the picture");
    // Faster has to look faster: the scale stands still, and there are more waves. Only then the next scale.
    { for (int i = 0; i < NUM_PARAMS; ++i) q[i] = kParams[i].def;
      q[MOD1_CYCLE] = 1; window = 0; float was = 0; int scales = 0, waves = 0; bool right = true;
      for (int k = 0; k <= 200; ++k) {
        q[MOD1_RATE] = k / 200.0f; DrawModulator(q + MOD1_RATE, 120, 29, &v, &window);
        int n = 0; for (int x = 1; x < Curve::WIDTH; ++x) n += v.high[x] >= 15 && v.high[x - 1] < 15;
        if (window == was) right = right && n >= waves; else { ++scales; was = window; }
        waves = n; right = right && n <= 21;
      }
      printf("     RATE from end to end: %d scales\n", scales);
      Check(right && scales > 1 && scales < 7, "RATE up: more waves on a scale that stands still"); }
    for (int i = 0; i < NUM_PARAMS; ++i) q[i] = kParams[i].def;
    std::string names = WaveName(q + MOD1_RATE); q[MOD1_SHAPE] = .65f; names += WaveName(q + MOD1_RATE); q[MOD1_SHAPE] = .5f; q[MOD1_SLOPE] = 1; names += WaveName(q + MOD1_RATE); q[MOD1_SLOPE] = 0; names += WaveName(q + MOD1_RATE);
    Check(names == "TRIANGLESINESAW UPSAW DOWN", names.c_str()); }
  printf("%d failures\n", failures);
  return failures != 0;
}
