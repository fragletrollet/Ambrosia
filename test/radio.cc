// RADIO: recordings exactly as they are, no clicks when the dial moves, no false tones at other speeds, and one radio for everybody.
// Set XXL_PRESETS to an empty folder first: it writes sound files there.
// radio FOLDER also writes the recordings that are built in, as WAV files.
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <vector>
#include "core/banks.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "plugin/library.h"
#include "plugin/stations.h"
#include "stmlib/utils/random.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
using namespace xxl;
static int fails = 0;
static void Check(const char* what, bool ok, double a = 0, double b = 0) { printf("%-100s %9.4f %9.4f %s\n", what, a, b, ok ? "" : "WRONG"); fails += !ok; }
typedef std::vector<float> Sound;
static double Level(const Sound& s, size_t from = 0) { double e = 0; for (size_t i = from; i < s.size(); ++i) e += s[i] * s[i]; return 10 * log10(e / (s.size() - from) + 1e-12); }
static double Bend(const Sound& s) { double m = 0; for (size_t i = 60; i < s.size(); ++i) m = std::max(m, double(fabsf(s[i] - 2 * s[i - 1] + s[i - 2]))); return m; }      // a click is a large one. Not where it starts
static double Tone(const Sound& x, double hz) {      // amplitude
  std::complex<double> z = 0; const int n = int(x.size()); for (int i = 0; i < n; ++i) z += double(x[i]) * (1 - cos(2 * M_PI * i / n)) * std::polar(1.0, -2 * M_PI * hz * i / 48000); return 2 * std::abs(z) / n; }

struct Box { std::vector<std::vector<int16_t>> data; StationSet set; void Add(const std::vector<int16_t>& d) { data.push_back(d); set.count = int(data.size()); for (int i = 0; i < set.count; ++i) set.at[i] = { data[i].data(), int(data[i].size()) }; } };
static std::vector<int16_t> Sine(double hz, int n, double level = .5) { std::vector<int16_t> d(n); for (int i = 0; i < n; ++i) d[i] = int16_t(lrint(32767 * level * sin(2 * M_PI * hz * i / 48000))); return d; }
struct One { Radio r; RadioKnobs k = { 0, 0, .5f, 0, PLAYS_ON }; Sound out; One() { r.Init(1); }
  void Run(const StationSet& s, int blocks, bool restart = false, bool heard = true) { float x[kBlock]; for (int i = 0; i < blocks; ++i) { r.Process(s, k, restart && !i, heard, x); out.insert(out.end(), x, x + kBlock); } } };

struct Rig {
  std::unique_ptr<Engine> e{new Engine}; Sound out;
  explicit Rig(const StationSet& s, int parts = 1) { static const WaveSet w = ReadyBanks(); stmlib::Random::Seed(7); e->SetWaves(&w); e->SetStations(&s);
    for (int k = 0; k < parts; ++k) { float* p = e->params(k); const float set[][2] = { { OSC_A_DRIFT, 0 }, { OSC_B_DRIFT, 0 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { AMP_FX, 0 }, { AMP_SPREAD, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { MUL_A, .7f }, { MUL_B, 0 }, { OSC_A_RADIO, 1 }, { OSC_A_HARMONICS, 0 }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f } };
      for (auto& q : set) p[int(q[0])] = q[1]; if (parts > 1) { p[VOICE_COUNT] = 16 / parts; p[PART_CHANNEL] = float(k + 1); } } }
  float* p(int part = 0) { return e->params(part); }
  void Key(int note, bool on = true, int channel = 0) { uint8_t m[3] = { uint8_t((on ? 0x90 : 0x80) | channel), uint8_t(note), 100 }; e->Midi(m, 3); }
  void Run(double s) { float a[kBlock], b[kBlock]; for (int i = 0; i < int(s * 4000); ++i) { e->Render(a, b); out.insert(out.end(), a, a + kBlock); } }
  Sound Take(double s) { out.clear(); Run(s); return out; }
};

// A WAV file of any kind, with a sine.
static void Wav(const std::string& name, int kind, int bits, int channels, int rate, double hz, int frames, bool wide = false) {
  std::string d; const auto Put = [&](uint64_t v, int n) { for (int i = 0; i < n; ++i) d += char(v >> (8 * i)); };
  const int each = channels * bits / 8; const uint32_t bytes = uint32_t(frames) * each;
  d += "RIFF"; Put(60 + bytes, 4); d += "WAVEJUNK"; Put(3, 4); d += "abc"; d += '\0';
  d += "fmt "; Put(wide ? 40 : 16, 4); Put(wide ? 0xfffe : kind, 2); Put(channels, 2); Put(rate, 4); Put(rate * each, 4); Put(each, 2); Put(bits, 2); if (wide) { Put(22, 2); Put(bits, 2); Put(0, 4); Put(kind, 2); d += std::string(14, 'x'); }
  d += "data"; Put(bytes, 4);
  for (int i = 0; i < frames; ++i) for (int c = 0; c < channels; ++c) { const double v = .5 * sin(2 * M_PI * hz * i / rate);
    if (kind == 3 && bits == 32) { float f = float(v); uint32_t u; memcpy(&u, &f, 4); Put(u, 4); } else if (kind == 3) { uint64_t u; memcpy(&u, &v, 8); Put(u, 8); }
    else if (bits == 8) Put(uint64_t(lrint(v * 127) + 128), 1); else Put(uint64_t(int64_t(llrint(v * (pow(2, bits - 1) - 1)))), bits / 8); }
  FILE* f = fopen(name.c_str(), "wb"); if (f) { fwrite(d.data(), 1, d.size(), f); fclose(f); }
}
static void FileTest() {
  const std::string root = library::Folder() + "/Radio", one = root + "/kinds"; std::filesystem::create_directories(one); std::filesystem::create_directories(root + "/10"); std::filesystem::create_directories(root + "/2"); std::filesystem::create_directories(root + "/nothing");
  Wav(one + "/a.wav", 1, 16, 1, 48000, 440, 48000); Wav(one + "/B.WAV", 1, 24, 2, 44100, 440, 44100); Wav(one + "/c.wav", 1, 32, 1, 96000, 440, 96000, true); Wav(one + "/d.wav", 3, 32, 2, 48000, 440, 48000, true); Wav(one + "/e.wav", 3, 64, 1, 32000, 440, 32000); Wav(one + "/f.wav", 1, 8, 1, 22050, 440, 22050);
  { FILE* f = fopen((one + "/g.raw").c_str(), "wb"); const std::vector<int16_t> d = Sine(440 * 48000 / 44100.0, 44100); fwrite(d.data(), 2, d.size(), f); fclose(f); f = fopen((one + "/broken.wav").c_str(), "wb"); fputs("RIFF1234WAVEfmt ", f); fclose(f); }
  Wav(root + "/10/x.wav", 1, 16, 1, 48000, 440, 100); Wav(root + "/2/x.wav", 1, 16, 1, 48000, 440, 100);
  const std::vector<std::string> f = stations::Folders(); Check("folders with recordings, in order", f.size() == 3 && f[0] == "2" && f[1] == "10" && f[2] == "kinds", double(f.size()));
  StationList l = stations::Fill("kinds"); Check("files that can be read", l.files.size() == 7, double(l.files.size()));
  l.files.push_back("gone.wav");
  const auto all = stations::Load(l); const stations::Sizes sizes = stations::Measure(l);
  Check("  one that is missing is an empty station", all && all->set.count == 8 && all->set.at[7].length == 0 && sizes.missing == 1 && !sizes.cut);
  for (int i = 0; i < 7; ++i) { const StationSet::Station& s = all->set.at[i]; Sound x(s.length); for (int k = 0; k < s.length; ++k) x[k] = s.data[k] / 32768.0f; Sound mid(x.begin() + 4800, x.begin() + 43200); const double a = Tone(mid, 440), rest = pow(10, Level(mid) / 10) - a * a / 2;
    char t[90]; snprintf(t, sizeof(t), "  %s: one second, the same tone; what is not it, dB", l.files[i].c_str()); const double db = 10 * log10(std::max(rest, 1e-12) / (a * a / 2)); Check(t, abs(s.length - 48000) <= 1 && sizes.length[i] == s.length && fabs(a - .5) < .01 && db < (i == 5 ? -40 : -75), a, db); }
  // More than fits: only the long ones are cut. Empty minutes, written quickly.
  std::filesystem::create_directories(root + "/long"); for (int i = 0; i < 3; ++i) { const std::string n = root + "/long/" + char('a' + i) + ".raw"; fclose(fopen(n.c_str(), "wb")); std::filesystem::resize_file(n, i ? 44100 * 2 * 600 : 44100 * 2 * 60); }
  const StationList g = stations::Fill("long"); const stations::Sizes s = stations::Measure(g); const auto big = stations::Load(g); double total = 0; for (int n : s.length) total += n;
  Check("too long: cut to fit, the short one whole", s.cut && s.length[0] == 60 * 48000 && s.length[1] == s.length[2] && total <= kStationSamples && total > kStationSamples - 4 && big->set.at[1].length == s.length[1], total / 48000, s.length[1] / 48000.0);
  std::atomic<bool> stop{true}; Check("  and it can be stopped", !stations::Load(g, &stop));
  std::filesystem::remove_all(root + "/long");
}

static void Write(const std::string& name, const StationSet::Station& s) {
  FILE* f = fopen(name.c_str(), "wb"); if (!f) return;
  const uint32_t n = s.length * 2, h[11] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00010001, 48000, 96000, 0x00100002, 0x61746164, n };
  fwrite(h, 4, 11, f); fwrite(s.data, 2, s.length, f); fclose(f);
}

int main(int argc, char** argv) {
#ifdef __SSE2__
  _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
  const auto begun = std::chrono::steady_clock::now();
  const StationSet& own = BuiltInStations();
  const double made = std::chrono::duration<double>(std::chrono::steady_clock::now() - begun).count();
  Check("seconds to make what is built in", made < 20, made);
  for (int i = 0; i < own.count; ++i) {
    const StationSet::Station& s = own.at[i]; Sound x(s.length); for (int k = 0; k < s.length; ++k) x[k] = s.data[k] / 32768.0f;
    float peak = 0; for (float v : x) peak = std::max(peak, fabsf(v));
    char t[90]; snprintf(t, sizeof(t), "  %s: level, peak", BuiltInName(i)); Check(t, Level(x) > -30 && Level(x) < -14 && peak <= 1 && peak > .2f, Level(x), peak);
    if (argc > 1) Write(std::string(argv[1]) + "/" + BuiltInName(i) + ".wav", s);
  }

  Box b; std::vector<int16_t> noise(48000); srand(3); for (auto& v : noise) v = int16_t(rand() % 40000 - 20000);
  b.Add(noise); b.Add(Sine(400, 48000)); b.Add(Sine(600, 24000)); b.Add(Sine(15000, 48000));
  { One o; o.Run(b.set, 3900); int wrong = 0; for (size_t i = 0; i < o.out.size(); ++i) wrong += i < 47000 && o.out[i] != noise[i] / 32768.0f;
    Check("at the recorded speed: every sample as it is, from the very first one", wrong <= kBlock * 4, wrong); }
  // Speed.
  for (float semi : { 12.0f, 7.0f, -5.0f }) { One o; o.k.station = .3f; o.k.speed = semi; o.Run(b.set, 4000); Sound s(o.out.begin() + 9600, o.out.begin() + 40000); const double hz = 400 * exp2(semi / 12), a = Tone(s, hz), all = Level(s), rest = pow(10, all / 10) - a * a / 2;
    char t[90]; snprintf(t, sizeof(t), "speed %+.0f: the tone is where it should be; what is not it, dB", semi); const double db = 10 * log10(std::max(rest, 1e-12) / (a * a / 2)); Check(t, fabs(a - .5) < .02 && db < -50, a, db); }
  { One o; o.k.station = .8f; o.k.speed = 12; o.Run(b.set, 4000); Sound s(o.out.begin() + 9600, o.out.end()); Check("15 kHz an octave up is 30 kHz: gone, not a false tone. dB", Level(s) < -55, Level(s)); }
  // Moves. A sine of 600 Hz bends by .003 at most.
  const double calm = .5 * pow(2 * M_PI * 600 / 48000, 2);
  { One o; o.k.station = .3f; o.Run(b.set, 2000); for (int i = 0; i < 40; ++i) { o.k.station = i & 1 ? .3f : .6f; o.Run(b.set, 30 + 17 * i); } Check("changing the station does not click", Bend(o.out) < 1.5 * calm, Bend(o.out), calm); }
  { One o; o.k.station = .3f; for (int i = 0; i < 60; ++i) { o.k.start = (i * 37 % 60) / 61.0f; o.Run(b.set, 23 + 7 * i); } Check("moving START does not click", Bend(o.out) < 1.5 * calm, Bend(o.out), calm); }
  { One o; o.k.station = .3f; for (int i = 0; i < 3000; ++i) { o.k.start = .2f + i * .0002f; o.Run(b.set, 1); } Check("  nor turning it slowly", Bend(o.out) < 2 * calm, Bend(o.out), calm); }
  for (int plays : { PLAYS_LOOP, PLAYS_ONCE }) { One o; o.k.station = .3f; o.k.plays = plays; for (int i = 0; i < 60; ++i) o.Run(b.set, 37 + 11 * i, true); Check("notes that restart it: no more than the slope the recording starts with", Bend(o.out) < .04, Bend(o.out), calm); }
  { Box c; c.Add(Sine(403.7, 10007)); One o; o.Run(c.set, 8000); Check("nor does a loop whose end does not fit", Bend(o.out) < .03, Bend(o.out), calm); }
  { One o; o.k.station = .3f; for (int i = 0; i < 4000; ++i) { o.k.speed = 24 * sinf(i * .01f); o.Run(b.set, 1); } Check("nor does bending the speed", Bend(o.out) < 20 * calm, Bend(o.out), calm); }
  // Once, and unheard.
  { One o; o.k.station = .6f; o.k.plays = PLAYS_ONCE; o.Run(b.set, 1, true); o.Run(b.set, 2100); Sound end(o.out.end() - 500, o.out.end()); Check("ONCE: plays to the end, then silence", fabsf(o.out[23000]) + fabsf(o.out[23020]) > .01f && Level(end) < -110, Level(end)); }
  { Box c; std::vector<int16_t> ramp(48000); for (int i = 0; i < 48000; ++i) ramp[i] = int16_t(i / 2); c.Add(ramp); One o; o.Run(c.set, 10); o.Run(c.set, 1000, false, false); o.Run(c.set, 100); const float at = o.out.back() * 65536; Check("RUNS ON: it went on while nobody listened", fabs(at - 13319) < 3, at, 13319);
    One q; q.k.plays = PLAYS_LOOP; q.k.start = .5f; q.Run(c.set, 1, true); q.Run(c.set, 1000, false, false); q.Run(c.set, 1, true); q.Run(c.set, 99); Check("NOTE: from START with each note", fabs(q.out.back() * 65536 - 25199) < 3, q.out.back() * 65536, 25199); }
  // Tuning.
  { const auto at = [&](float tune) { One o; o.k.station = .3f; o.k.tuning = tune; o.Run(b.set, 8000); return Sound(o.out.begin() + 48000, o.out.end()); };
    const Sound mid = at(.5f), near = at(.54f), off = at(.75f), far = at(1), left = at(0);
    Check("TUNING: the middle and a little beside it are clean", mid == near);
    Check("  further off: less of the station, and static", Tone(off, 400) < .8 * Tone(mid, 400) && Level(off) > -40, Tone(off, 400), Level(off));
    Check("  at the end: the neighbour, after or before", Tone(far, 600) > 2 * Tone(far, 400) && Tone(left, 600) < .01, Tone(far, 600), Tone(far, 400));
    double top = 0; for (float v : far) top = std::max(top, double(fabsf(v))); Check("  never wild", top < 1.3, top);
    One o; o.k.station = .3f; for (int i = 0; i < 4000; ++i) { o.k.tuning = .5f + .14f * sinf(i * .003f); o.Run(b.set, 1); } Check("  turning it: no jumps", Bend(o.out) < .5, Bend(o.out)); }
  { Box c; One o; o.Run(c.set, 100); Check("no recordings at all: silence", Level(o.out) < -100); c.Add({}); One q; q.k.tuning = .9f; q.Run(c.set, 4000); Check("a recording that is missing: only static", Level(q.out) > -60 && Level(q.out) < -5, Level(q.out));
    Box d; d.Add({ 5 }); d.Add({ 1000, -1000, 5 }); One r; r.k.tuning = .8f; r.k.speed = 60; r.Run(d.set, 500); r.k.station = .9f; r.Run(d.set, 500); r.k.plays = PLAYS_ONCE; r.Run(d.set, 500, true); bool fine = true; for (float v : r.out) fine &= fabsf(v) < 2; Check("recordings of one and three samples", fine); }

  if (getenv("XXL_PRESETS")) FileTest();

  // In the synth.
  { Rig r(b.set); r.p()[OSC_A_HARMONICS] = .3f; r.Key(48); r.Run(.5); const double one = Tone(r.Take(1), 400); r.Key(67); r.Run(.3); const double two = Tone(r.Take(1), 400), other = Tone(r.out, 400 * exp2(7 / 12.0));
    Check("every note hears the same recording at the same speed", one > .01 && other < .002, one, two);
    r.p()[OSC_A_KEYS] = 1; r.Run(.2); const double k = Tone(r.Take(1), 400 * exp2(7 / 12.0)); Check("  with KEYS the newest note sets the speed, for all", k > 1.5 * one, k); }
  { Rig r(b.set, 2); r.p(0)[OSC_A_HARMONICS] = .3f; r.p(1)[OSC_A_HARMONICS] = .6f; r.Key(60, true, 0); r.Run(.3); const double a = Tone(r.Take(.5), 400); r.Key(60, true, 1); r.Run(.3); const Sound s = r.Take(.5);
    Check("two parts on one radio: the newest note has the dial", a > .01 && Tone(s, 600) > 1.5 * a && Tone(s, 400) < .002, Tone(s, 600), Tone(s, 400));
    r.p(1)[OSC_A_DIAL] = 0; r.Run(.3); const Sound t = r.Take(.5); Check("  a part that only LISTENS leaves the station alone", Tone(t, 400) > 1.5 * a && Tone(t, 600) < .002, Tone(t, 400), Tone(t, 600));
    r.p(1)[OSC_A_RADIO] = 2; r.p(1)[OSC_A_DIAL] = 1; r.Run(.3); const Sound u = r.Take(.5); Check("  the other radio has its own", Tone(u, 400) > .01 && Tone(u, 600) > .01, Tone(u, 400), Tone(u, 600)); }
  { Rig r(b.set); r.p()[OSC_A_HARMONICS] = .3f; r.Key(60); r.Run(.5); r.out.clear(); for (int i = 0; i < 30; ++i) { r.p()[OSC_A_RADIO] = float(i % 3); r.p()[OSC_A_MODEL] = float(i % 24); r.Run(.02); } float top = 0; for (float v : r.out) top = std::max(top, fabsf(v)); Check("between RADIO and the models and back", top < 1.01f, top); }
  { std::vector<float> h(kNumHost); LoadSound(3, 2, h.data()); for (int k = 0; k < kNumHost; ++k) { int part, q; FromHost(k, &part, &q); if (q == OSC_B_RADIO && part == 2) h[k] = 2; }
    std::vector<float> g(kNumHost); LoadSound(1, 2, g.data()); Check("a SOUND keeps it", ReadSound(WriteSound(h.data(), 2), 2, g.data()) && g[HostIndex(2, OSC_B_RADIO)] == 2); Check("  and a song from before has none", MissingOf(1, OSC_A_RADIO) == 0 && MissingOf(1, OSC_A_DIAL) == 1); }
  { StationList l; l.folder = "my rain"; l.files = { "a b.wav", "2.raw" }; Check("the names of the recordings are kept", ReadStations(WriteStations(l)) == l && ReadStations("").files.empty());
    Check("  built in: all, or the first ten", WriteStations(StationList()) == "*82" && ReadStations("*82") == StationList() && ReadStations("*44").set == SET_44 && WriteStations(ReadStations("*44")) == "*44" && ReadStations("*46").set == SET_46 && WriteStations(ReadStations("*46")) == "*46" && ReadStations("*53").set == SET_53 && ReadStations("*53").Count() == 53 && ReadStations("*").set == SET_FIRST_30 && ReadStations("").set == SET_FIRST_TEN && WriteStations(ReadStations("")) == "" && StationList().Count() == 82 && ReadStations("*44").Count() == 44 && ReadStations("*").Count() == 30 && ReadStations("").Count() == 10);
    std::vector<float> h(kNumHost), g(kNumHost); Bank bank; Waves waves; StationList got; LoadSetup(0, h.data(), &bank); const StationList all;
    const auto Kept = [&](bool radio, const StationList& l, bool strip) { h[HostIndex(1, OSC_B_RADIO)] = radio; std::string t = WriteSetup(h.data(), bank, waves, l); const size_t at = t.find("#radio"); if (strip && at != std::string::npos) t.erase(at, t.find('\n', at) + 1 - at); got = StationList(); got.folder = "?"; return ReadSetup(t, g.data(), &bank, &waves, &got); };
    Check("  a SETUP keeps which", Kept(true, all, false) && got == all && Kept(true, l, false) && got == l && Kept(true, ReadStations(""), false) && got.set == SET_FIRST_TEN);
    Check("  one from the first list has the ten, one without RADIO all", Kept(true, all, true) && got.set == SET_FIRST_TEN && Kept(false, all, true) && got == all); }
  const StationSet& was = BuiltInStations(SET_53);
  { bool same = BuiltInStations(SET_FIRST_TEN).count == kFirstTen; for (int i = 0; i < kFirstTen; ++i) { const int k = StationSet::Place(InAllStations((i + .5f) / 10, SET_FIRST_TEN, SET_53), kStations53); same &= k == kWasAt[3 * i + 1] && !strcmp(BuiltInName(k, SET_53), BuiltInName(i, SET_FIRST_TEN)) && BuiltInLength(k, SET_53) == BuiltInLength(i, SET_FIRST_TEN) && was.at[k].data == BuiltInStations(SET_FIRST_TEN).at[i].data; }
    Check("the first ten are found again", same);
    double total = 0; bool named = true; for (int i = 0; i < kAllStations; ++i) { total += own.at[i].length; named &= own.at[i].length == BuiltInLength(i); } Check("all that is built in: seconds", named && own.count == kAllStations, total / 48000);
    int most = 0; for (int i = 0; i < kAllStations; ++i) most = std::max(most, own.at[i].length + own.at[(i + 1) % kAllStations].length + own.at[(i + kAllStations - 1) % kAllStations].length); Check("  a station with both neighbours and the copies, MB of the 64 of a voice card", most * 2.63 / 1048576 < 64, most * 2.63 / 1048576); }
  // The list of today: in tune, and the older ones as they were.
  { bool tuned = own.arrives && !was.arrives, plain = true; for (int i = 0; i < kAllStations; ++i) { const StationKey& k = kDial[i]; tuned &= fabs(1200 * log2(own.tune[i]) - k.cents) < .01 && (k.root < 0) == !k.notes && (k.root < 0 || (k.notes >> k.root & 1)); } for (int i = 0; i < kStations53; ++i) plain &= was.tune[i] == 1;
    Check("the list of today is tuned, the 53 are as recorded", tuned && plain);
    const int white = 0xab5, light = 0xad5; int clash = 0; for (const StationKey& k : kDial) clash += (k.notes & ~white) && (k.notes & ~light); Check("  all but BELLS and SURRENDER fit the white keys, or those with F sharp", clash == 2 && (kDial[D_BELLS].notes & ~white & ~light) && (kDial[D_SURRENDER].notes & ~white & ~light), clash);
    bool back = true; for (int i = 0; i < kStations53; ++i) { const int k = kNow[i]; const float h = InAllStations((i + .4f) / 53, SET_53); back &= StationSet::Place(h, kAllStations) == (k & ~kGone) && StillThere((i + .4f) / 53, SET_53) == (!(k & kGone) && !kDial[k & ~kGone].cents) && ((k & kGone) || (StationSet::Place(InAllStations(h, SET_ALL, SET_53), 53) == i && !strncmp(BuiltInName(k), BuiltInName(i, SET_53), strlen(BuiltInName(i, SET_53))) && own.at[k].data == was.at[i].data)); } Check("  each of the 53 is found, or one like it, and the way back", back);
    // The two dials before it are kept beside it. What is in both, at the same speed, is the same memory, and the way to the new one and back ends where it began.
    for (int set : { SET_46, SET_44 }) { const StationSet& first = BuiltInStations(set); const StationKey* const keys = set == SET_46 ? kDial46 : kDial44; const int n = StationsOf(set); bool kept = first.arrives && first.count == n && first.weather == (set == SET_44); int there = 0;
      for (int i = 0; i < n; ++i) { const float h = (i + .5f) / n, g = InAllStations(h, set); const int k = StationSet::Place(g, kAllStations); const bool still = StillThere(h, set); there += still; kept &= own.at[k].data == first.at[i].data && fabs(1200 * log2(first.tune[i]) - keys[i].cents) < .01 && first.at[i].length == BuiltInLength(i, set) && still == (own.tune[k] == first.tune[i]) && StationSet::Place(InAllStations(g, SET_ALL, set), n) == i; }
      Check(set == SET_46 ? "  the first dial is kept, and all 46 of its stations are in that of today" : "  the second too, and all but BELLS, which had another speed there", kept && there == (set == SET_46 ? 46 : 43), there); }
    { bool all = true; std::vector<bool> heard(kSources); for (int i = 0; i < kSources; ++i) all &= !(kNow[i] & kGone); for (const StationKey& k : kDial) heard[k.from] = true; for (bool h : heard) all &= h; for (int i = 0; i < kAllStations; ++i) for (int k = 0; k < i; ++k) all &= strcmp(BuiltInName(i), BuiltInName(k)) != 0; Check("  the dial of today has every station there ever was, each under its own name", all && kAllStations == kSources, kAllStations); }
    bool sources = true; for (int i = 0; i < kSources; ++i) { if (!(kNow[i] & kGone)) sources &= kDial[kNow[i]].from == i; if (!(kNow46[i] & kGone)) sources &= kDial46[kNow46[i]].from == i; if (!(kNow44[i] & kGone)) sources &= kDial44[kNow44[i]].from == i; } for (const StationKey& k : kDial) sources &= !(kNow[k.from] & kGone); for (const StationKey& k : kDial46) sources &= !(kNow46[k.from] & kGone); for (const StationKey& k : kDial44) sources &= !(kNow44[k.from] & kGone); Check("  and all tables lead to their sources", sources);
    Check("  the display knows the key", KeyOf(D_CHOIR) == "A MIN" && KeyOf(D_SHORTWAVE) == "F" && KeyOf(D_NUMBERS) == "");
    Rig r(own); r.p()[OSC_A_HARMONICS] = (D_SHORTWAVE + .5f) / kAllStations; r.Key(60); r.Run(1); const Sound in = r.Take(2); Rig q(was); q.p()[OSC_A_HARMONICS] = (W_SHORTWAVE + .5f) / 53; q.Key(60); q.Run(1); const Sound out = q.Take(2); Check("  SHORTWAVE: F5 now, 712 Hz then", Tone(in, 698.5) > 3 * Tone(in, 712) && Tone(out, 712) > 3 * Tone(out, 698.5), Tone(in, 698.5), Tone(out, 712)); }
  // The dial: clean in the inner half of a station, and a way from each to the next without a jump, both ways and at the ends.
  { const auto At = [&](float place) { Rig r(own); r.p()[OSC_A_HARMONICS] = place / kAllStations; r.p()[OSC_A_MORPH] = .5f; r.Key(60); r.Run(1); return r.Take(4); };
    const Sound mid = At(D_SHORTWAVE + .5f), edge = At(D_SHORTWAVE + .26f); double off = 0; for (size_t i = 0; i < mid.size(); ++i) off = std::max(off, double(fabsf(mid[i] - edge[i]))); Check("the dial: the inner half of a station is clean", off == 0, off);
    const Sound a = At(D_SHORTWAVE + .0001f), b = At(D_SHORTWAVE - .0001f); Check("  halfway both are heard, the same from either side", fabs(Level(a) - Level(b)) < 1 && Tone(a, 698.5) > .2 * Tone(mid, 698.5) && Tone(b, 698.5) > .2 * Tone(mid, 698.5), Level(a), Level(b));
    Rig r(own); r.p()[OSC_A_MORPH] = .5f; r.p()[OSC_A_HARMONICS] = (D_DARK_CELLOS + .5f) / kAllStations; r.Key(60); r.Run(1); r.out.clear(); double most = 0, least = 0; 
    for (int i = 0; i < 3000; ++i) { r.p()[OSC_A_HARMONICS] = (D_WAVES + .5f + (D_DARK_CELLOS - D_WAVES) * .5f * (1 + cosf(i * 6.2831853f / 3000))) / kAllStations; r.Run(.004); } const int piece = 4800; most = -99; least = 0; for (size_t i = 0; i + piece <= r.out.size(); i += piece) { const Sound q(r.out.begin() + i, r.out.begin() + i + piece); most = std::max(most, Level(q)); least = std::min(least, Level(q)); } Check("  a slow way there and back is never silent and never loud, dB. The waves and the cellos pause at -40 themselves", least > -60 && most < -5, least, most); }
  // Every station of the older sets is among the 53: the same memory, where dial.h says.
  { bool same = true; int k = 0; std::vector<bool> seen(kStations53); for (int set : { SET_FIRST_30, SET_CHAMBER, SET_VOICES, SET_SOUL }) { const StationSet& s = BuiltInStations(set); for (int i = 0; i < s.count; ++i, ++k) { const int to = kWasAt[k]; same &= !seen[to] && was.at[to].data == s.at[i].data && !strcmp(BuiltInName(to, SET_53), BuiltInName(i, set)); seen[to] = true; for (float u : { 0.f, .5f, .98f }) same &= StationSet::Place(InAllStations((i + u) / s.count + (u ? 0 : 1e-5f), set, SET_53), kStations53) == to; } }
    { const int c = D_DARK_CELLOS; Check("between two that are not weather: the weather of the bank, no whistle", own.weather && !BuiltInStations(SET_46).weather && own.bed[c] == D_WAVES && own.bed[D_RAIN] == -1 && own.bed[D_VINYL] == -1 && own.bed[D_LULLABY] == D_RAIN && BuiltInStations(SET_44).bed[E_LULLABY] == E_ROOF); }
    Check("the older sets are among the 53", same && k == kStations53 && !strcmp(BuiltInName(D_VINYL + 1), "CHOIR") && !strcmp(SceneOf(D_VINYL).name, "LP, RADIO") && !strcmp(SceneOf(kAllStations - 1).name, "PAPER, METAL") && !strcmp(SceneOf(43, SET_44).name, "STORM") && !strcmp(SceneOf(45, SET_46).name, "ORBIT"), k);
    // A setup with a clean station and steps that change it, before and after. With MORPH off the middle it stays as it is.
    for (int set : { SET_FIRST_30, SET_CHAMBER, SET_53, SET_46, SET_44 }) for (int drift = 0; drift < 2; ++drift) { std::vector<float> h(kNumHost); Bank bank; LoadSetup(0, h.data(), &bank); for (int i = 0; i < kNumHost; ++i) { int part, q; FromHost(i, &part, &q); h[i] = DefaultOf(part, q); }
      const auto P = [&](int p) -> float& { return h[HostIndex(0, p)]; }; P(OSC_A_RADIO) = 1; P(OSC_A_HARMONICS) = (set == SET_44 ? E_PIANO_BOX + .5f : set == SET_46 ? V_PIANO_BOX + .5f : set == SET_53 ? W_PIANO_BOX + .3f : set == SET_CHAMBER ? 6.3f : 17.3f) / StationsOf(set); P(OSC_A_MORPH) = drift ? .7f : .5f; P(OSC_A_MORPH_MOD) = 0; P(OSC_A_TIMBRE) = .2f;
      PartPattern p; p.num_locks = 1; p.lock[0] = { 0, OSC_A_HARMONICS, (set == SET_44 ? E_WOOD + .5f : set == SET_46 ? V_WOOD + .5f : set == SET_53 ? W_WOOD + .5f : set == SET_CHAMBER ? 8.5f : 1.5f) / StationsOf(set), 0, 0 }; bank.at[0][0] = std::make_shared<PartPattern>(p);
      StationList l; l.set = set; std::vector<float> g(kNumHost); Bank to; StationList got; const bool read = ReadSetup(WriteSetup(h.data(), bank, Waves(), l), g.data(), &to, nullptr, &got);
      if (drift) { Check("  a SETUP that turns MORPH stays as it is", read && got == l && fabsf(g[HostIndex(0, OSC_A_HARMONICS)] - P(OSC_A_HARMONICS)) < 1e-6f); continue; }
      std::vector<float> out[2]; for (int w = 0; w < 2; ++w) { Rig r(w ? own : BuiltInStations(set)); for (int q = 0; q < NUM_PARAMS; ++q) r.p()[q] = (w ? g : h)[HostIndex(0, q)]; r.Key(60); r.Run(3); out[w] = r.out; }
      double off = 0, all = 0; for (size_t i = 0; i < out[0].size(); ++i) { off += pow(out[0][i] - out[1][i], 2); all += pow(out[0][i], 2); }
      Check("  another SETUP sounds the same in the list of today: difference, level", read && got == StationList() && off == 0 && all > 1e-3, off, all);
      Check("  and its steps find their station", StationSet::Place(to.Get(0, 0).lock[0].value, kAllStations) == (set == SET_CHAMBER ? D_TINY_CLICKS : D_WOOD), to.Get(0, 0).lock[0].value * kAllStations); }
    for (int place : { int(W_VINYL), int(W_DARK_CELLOS) }) { std::vector<float> h(kNumHost), g(kNumHost); Bank bank, to; LoadSetup(0, h.data(), &bank); for (int i = 0; i < kNumHost; ++i) { int part, q; FromHost(i, &part, &q); h[i] = DefaultOf(part, q); } h[HostIndex(0, OSC_A_RADIO)] = 1; h[HostIndex(0, OSC_A_MORPH)] = .5f; h[HostIndex(0, OSC_A_MORPH_MOD)] = 0; h[HostIndex(0, OSC_A_HARMONICS)] = (place + .5f) / 53; StationList l, got; l.set = SET_53; Check("  one with a station that is retuned stays as it is", ReadSetup(WriteSetup(h.data(), bank, Waves(), l), g.data(), &to, nullptr, &got) && got == l && g[HostIndex(0, OSC_A_HARMONICS)] == h[HostIndex(0, OSC_A_HARMONICS)]); }
    std::vector<float> h(kNumHost), g(kNumHost); LoadSound(1, 0, h.data()); h[HostIndex(0, OSC_A_RADIO)] = 1; StationList l; l.set = SET_VOICES; std::string t = WriteSound(h.data(), 0, l); StationList got; const bool named = ReadSound(t, 0, g.data(), &got) && got == l;
    const size_t at = t.find("#radio"); t.erase(at, t.find('\n', at) + 1 - at); Check("a SOUND says which stations it had, and one from before had the 30", named && ReadSound(t, 0, g.data(), &got) && got.set == SET_FIRST_30); }
  { StationList l; l.folder = "my rain"; l.files = { "a b.wav", "2.raw" };
    Check("  and never lead out of their folder", ReadStations("..\ta.wav").files.empty() && ReadStations("x\t../a.wav\tb.wav").files.size() == 1); }
  // The load: sixteen voices, both radios fast and off the station.
  { const auto load = [&](bool radio) { Rig r(own); float* p = r.p(); p[VOICE_COUNT] = 16; p[OSC_A_RADIO] = radio; p[OSC_B_RADIO] = radio ? 2 : 0; p[MUL_B] = .6f; p[OSC_A_TUNE] = p[OSC_B_TUNE] = radio ? 24 : 0; p[OSC_A_MORPH] = p[OSC_B_MORPH] = .8f; for (int i = 0; i < 16; ++i) r.Key(40 + i); r.Run(.3); const auto t = std::chrono::steady_clock::now(); r.Run(2); return 50 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); };
    const double a = load(true), m = load(false); Check("% of a core for 16 voices: both radios at their hardest, two ordinary models", a < m * 1.1, a, m);
    One o; o.k.tuning = .8f; o.k.speed = 24; const auto t = std::chrono::steady_clock::now(); o.Run(own, 40000); const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 10; Check("% of a core for one radio", s < 10, s); }
  printf(fails ? "%d WRONG\n" : "radio ok\n", fails);
  return fails > 0;
}
