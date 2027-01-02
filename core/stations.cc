// The recordings that are built in, so that RADIO has something to play from the start. Thirteen are worked out here.
#include <algorithm>
#include <cmath>
#include <future>
#include <vector>

#include "core/piano.h"
#include "core/radio.h"
#include "core/reader.h"
#include "core/recordings.h"
#include "plaits/dsp/speech/lpc_speech_synth_controller.h"
#include "plaits/dsp/speech/lpc_speech_synth_words.h"

namespace xxl {

namespace {

const double kHz = 48000, kTwoPi = 6.283185307179586;
typedef std::vector<float> Tape;

struct Dice {
  uint32_t s;
  explicit Dice(uint32_t seed) : s(seed * 2654435761u + 1) {}
  float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) * (1 / 16777216.0f); }      // 0..1
  float both() { return 2 * (*this)() - 1; }
  float log(float lo, float hi) { return lo * powf(hi / lo, (*this)()); }
};
struct Band {      // two poles. out[0] low, out[1] band
  float a = 0, b = 0;
  float operator()(float x, float hz, float q, bool band) {
    const float g = tanf(3.14159265f * hz / float(kHz)), k = 1 / q, c = 1 / (1 + g * (g + k));
    const float v1 = c * (a + g * (x - b)), v2 = b + g * v1;
    a = 2 * v1 - a; b = 2 * v2 - b;
    return band ? k * v1 : v2;
  }
};
// A sound that rings: each partial a sine that dies away.
void Ring(Tape* t, double at, double hz, double seconds, double level, double phase = 0) {
  const int from = int(at * kHz), n = int(std::min(seconds * 7, 4.0) * kHz);
  const double w = kTwoPi * hz / kHz, r = exp(-1 / (seconds * kHz)), c = 2 * r * cos(w), d = -r * r;
  double y1 = level * sin(phase - w) / r, y2 = level * sin(phase - 2 * w) / (r * r);
  for (int i = 0; i < n; ++i) { const double y = c * y1 + d * y2; y2 = y1; y1 = y; (*t)[(from + i) % t->size()] += float(y); }      // what rings past the end goes on at the beginning
}
void Knock(Tape* t, Dice* d, double at, double hz, double q, double seconds, double level) {      // noise through a resonance
  Band f; const int from = int(at * kHz), n = int(seconds * 6 * kHz);
  for (int i = 0; i < n; ++i) (*t)[(from + i) % t->size()] += float(level * exp(-i / (seconds * kHz)) * f(d->both(), float(hz), float(q), true));
}
// One second too much is made, and faded over the beginning: no seam.
template <class F> Tape Endless(int n, F make) {
  const int over = int(kHz);
  Tape all(n + over), t(n);
  for (float& x : all) x = make();
  for (int i = 0; i < n; ++i) { const float u = i < over ? float(i) / over : 1; t[i] = sqrtf(u) * all[i] + (i < over ? sqrtf(1 - u) * all[n + i] : 0); }
  return t;
}

Tape Rain(int n) {
  Dice d(1); Band roof, air; float slow = .5f, to = .5f;
  Tape t = Endless(n, [&] { if (d() < 1e-5f) to = d(); slow += 2e-5f * (to - slow); const float x = d.both(); return .10f * (.6f + .6f * slow) * roof(x, 5200, .6f, true) + .05f * air(x, 500, .7f, false); });
  for (int i = 0; i < n / 170; ++i) { const float hz = d.log(900, 7000); Ring(&t, d() * n / kHz, hz, 4 / hz, .22 * d() * d(), 0); }
  for (int i = 0; i < n / 9000; ++i) { const double at = d() * n / kHz, hz = d.log(350, 900); Ring(&t, at, hz, .012, .25 * d()); Ring(&t, at + .009, hz * 1.9, .008, .15 * d()); }
  return t;
}
Tape Vinyl(int n) {      // six turns of a record at 33 1/3, all with the same scratch
  Dice d(2); Band a, b, r;
  Tape t = Endless(n, [&] { const float x = d.both(); return .012f * a(x, 6000, .5f, true) + .12f * b(x, 38, .8f, false) + .02f * r(x, 900, .5f, true); });
  const int turns = 6; const double turn = n / kHz / turns;
  for (int i = 0; i < n / 1900; ++i) Knock(&t, &d, d() * n / kHz, d.log(1200, 9000), 1, .00018, 1.1 * pow(d(), 4));
  for (int i = 0; i < 9; ++i) { const double at = d() * turn, level = .25 + .5 * d(), hz = d.log(900, 4000); for (int k = 0; k < turns; ++k) { Knock(&t, &d, at + k * turn, hz, 1, .0005, level); Ring(&t, at + k * turn, 70, .006, .2 * level); } }
  for (int i = 0; i < n; ++i) t[i] += float(.012 * sin(kTwoPi * std::round(50 * n / kHz) * i / n) + .006 * sin(kTwoPi * std::round(150 * n / kHz) * i / n));
  return t;
}
Tape Fire(int n) {
  Dice d(3); Band a, b; float slow = .3f, to = .3f;
  Tape t = Endless(n, [&] { if (d() < 4e-5f) to = d(); slow += 1e-4f * (to - slow); const float x = d.both(); return .5f * slow * a(x, 110, .8f, false) + .03f * slow * b(x, 1500, .6f, true); });
  for (int k = 0; k < n / 16000; ++k) {      // crackles come in flocks
    const double at = d() * n / kHz; const int many = 2 + int(14 * d() * d());
    for (int i = 0; i < many; ++i) Knock(&t, &d, at + .25 * d() * d(), d.log(900, 7000), 2, .0004 + .002 * d() * d(), 1.6 * d() * d());
  }
  for (int i = 0; i < n / 48000; ++i) { const double at = d() * n / kHz, hz = d.log(300, 800); Knock(&t, &d, at, hz, 3, .010, 1.3); Ring(&t, at, hz * .6, .02, .25); }
  return t;
}
Tape Wind(int n) {
  Dice d(4); Band a, b, c; float pitch = .5f, to = .5f, force = .5f, go = .5f;
  return Endless(n, [&] {
    if (d() < 2.5e-5f) to = d(); if (d() < 2e-5f) go = d();
    pitch += 2.5e-5f * (to - pitch); force += 2.5e-5f * (go - force);
    const float x = d.both(), hz = 260 * powf(4, pitch);
    return (.2f + force) * (.5f * a(x, hz, 9, true) + .3f * b(x, hz * 1.53f, 14, true) + .09f * c(x, 300, .6f, false));
  });
}
// Twelve hits, one each second, every one another piece: START chooses.
Tape Wood(int n) {
  static const double bar[4] = { 1, 2.57, 4.95, 8.1 };
  Dice d(5); Tape t(n);
  for (int k = 0; k < 12; ++k) {
    const double hz = 150 * pow(2, k * 2.6 / 11), ring = .055 * pow(.5, k / 9.0), at = k;
    for (int i = 0; i < 4; ++i) Ring(&t, at, hz * bar[i] * (1 + .03 * d.both()), ring / (1 + 1.1 * i), .5 * pow(.55, i) * (.7 + .6 * d()), d());
    Knock(&t, &d, at, hz * 7, .8, .0015, 1.2); Knock(&t, &d, at, hz * 1.4, 1.2, .012, .5);
  }
  return t;
}
Tape Clay(int n) {      // pots: a hollow that sings below the wall
  Dice d(6); Tape t(n);
  for (int k = 0; k < 12; ++k) {
    const double hz = 105 * pow(2, k * 2.2 / 11), at = k;
    Ring(&t, at, hz, .16, .5); Ring(&t, at, hz * 1.02, .06, .2);
    for (int i = 0; i < 5; ++i) Ring(&t, at, hz * (5.3 + 3.1 * i + 1.3 * d()), .035 / (1 + .5 * i), .22 * pow(.75, i) * (.5 + d()), kTwoPi * d());
    Knock(&t, &d, at, 2600, .7, .002, .8);
  }
  return t;
}
// Somebody reads numbers: the speech of Plaits with its own words, through a narrow channel.
Tape Numbers(int n) {
  using namespace plaits;
  Tape t(n);
  std::vector<uint8_t> memory(sizeof(LPCSpeechSynth::Frame) * kLPCSpeechSynthMaxFrames + 4096);
  stmlib::BufferAllocator allocator(memory.data(), memory.size());
  LPCSpeechSynthWordBank words; words.Init(word_banks_, LPC_SPEECH_SYNTH_NUM_WORD_BANKS, &allocator); words.Reset();
  const int kWords = 1;      // the bank with the numbers
  words.Load(kWords);
  Dice d(7); Band low, high;
  double at = .3;
  for (int k = 0; at < n / kHz - 1.2; ++k) {
    int start = 0, end = 0;
    words.GetWordBoundaries(d(), &start, &end);
    if (end <= start) break;
    LPCSpeechSynth voice; voice.Init();
    const int each = int(kHz / kLPCSpeechSynthFPS) / 6 * 6, rate = 6;      // the voice runs at 8 kHz
    float last = 0, now = 0; int place = int(at * kHz);
    for (int f = start; f < end; ++f) {
      voice.PlayFrame(words.frames(), float(f), true);
      for (int i = 0; i < each / rate; ++i) {
        float excitation = 0, sample = 0;
        voice.Render(.5f, .9f, &excitation, &sample, 1);
        last = now; now = sample;
        for (int j = 0; j < rate; ++j, ++place) if (place < n) t[place] += last + (now - last) * j / rate;
      }
    }
    at = place / kHz + (k % 5 == 4 ? .9 : .28);
  }
  for (float& x : t) { x = high(x, 3000, .7f, false); x = x - low(x, 350, .7f, false) + .006f * d.both(); }
  return t;
}
Tape Shortwave(int n) {
  Dice d(8); Band a, b; Tape t = Endless(n, [&] { const float x = d.both(); return .1f * a(x, 1700, .7f, true); });
  double phase = 0, other = 0, slow = 0, to = 0;
  static const char* const morse = ".- -- -... .-. --- ... .. .-   ";      // the name of the synth
  std::vector<char> key; const int dot = 3100;
  for (const char* c = morse; *c; ++c) { key.insert(key.end(), *c == ' ' ? 2 * dot : *c == '.' ? dot : 3 * dot, *c != ' '); key.insert(key.end(), dot, 0); }
  double open = 0;
  for (int i = 0; i < n; ++i) {
    if (d() < 2e-5f) to = d.both();
    slow += 2e-5 * (to - slow);
    open += .01 * (key[i % key.size()] - open);
    const double edge = std::min(1.0, std::min(i, n - i) / 4800.0);
    phase += 712 / kHz; other += 900 * pow(2, slow * 1.5) / kHz;
    t[i] += float(edge * (.28 * (.6 + .4 * slow) * open * sin(kTwoPi * phase) + .05 * sin(kTwoPi * other) + .04 * b(d.both(), float(1100 * pow(2, slow)), 20, true)));
  }
  return t;
}
Tape Clockwork(int n) {      // exactly eight seconds: 120 beats a minute
  Dice d(9); Tape t(n);
  for (int k = 0; k < 32; ++k) {
    const double at = k * .25, hz = k & 1 ? 2100 : 2650;
    Ring(&t, at, hz, .006, .30); Ring(&t, at, hz * 2.3, .004, .2); Knock(&t, &d, at, 4200, 1.5, .0012, .6); Knock(&t, &d, at + .031, 3100, 1.5, .0009, .25);
    if (k % 8 == 0) { Ring(&t, at, 190, .05, .25); Knock(&t, &d, at, 700, 1, .006, .5); }
    if (k % 16 == 14) for (int i = 0; i < 9; ++i) Knock(&t, &d, at + .024 * i, 3600 + 90 * i, 2, .0011, .35);      // a ratchet
  }
  return t;
}
Tape Choir(int n) {      // many detuned voices on a tired tape
  Dice d(10); Tape t(n); Band f[3], top;
  static const double chord[] = { 110, 164.81, 220, 261.63, 329.63, 493.88 };
  struct V { double phase, hz, slow, rate; }; std::vector<V> v;
  const double whole = n / kHz;
  for (double c : chord) for (int i = 0; i < 4; ++i) v.push_back({ d(), std::round(c * pow(2, .12 * d.both() / 12) * whole) / whole, d(), (1 + int(5 * d())) / whole });      // whole periods, so that it goes round
  for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < n; ++i) {      // the filters settle in the first round
    const double time = i / kHz; double x = 0;
    for (V& q : v) { const double p = time * q.hz + q.phase + .0012 * q.hz * sin(kTwoPi * (time * 3 / whole)) , s = p - floor(p); x += (s - .5) * (.6 + .4 * sin(kTwoPi * (time * q.rate + q.slow))); }
    const float y = float(x * .04), m = .5f + .5f * float(sin(kTwoPi * time / whole));
    t[i] = top(f[0](y, 420 + 260 * m, 6, true) * 1.2f + f[1](y, 950 + 250 * m, 8, true) * .8f + f[2](y, 2600, 8, true) * .35f + .15f * y, 5200, .6f, false) + .002f * d.both();
  }
  return t;
}

Tape Embers(int n) {      // what is left of a fire: only the crackles, close by, from single ticks to showers
  Dice d(11); Band a;
  Tape t = Endless(n, [&] { return .02f * a(d.both(), 300, .5f, false); });
  for (int i = 0; i < n / 5200; ++i) Knock(&t, &d, d() * n / kHz, d.log(2500, 11000), 1.5, .0002 + .0006 * d(), .9 * pow(d(), 3));
  for (int k = 0; k < n / 30000; ++k) {      // one large, and small ones behind it that come ever more seldom
    double at = d() * n / kHz, gap = .004 + .01 * d(), level = .5 + .9 * d(); const double hz = d.log(700, 3200);
    Ring(&t, at, hz * .25, .012, .25 * level);
    for (int i = 0; i < 26; ++i) { Knock(&t, &d, at, hz * (.8 + 1.6 * d()), 2.5, .0005 + .0016 * d(), level * (.3 + .7 * d())); at += gap * (.3 + 1.4 * d()); gap *= 1.16; level *= .87; }
  }
  return t;
}
Tape Static(int n) {      // charges that jump over: bursts that tighten into a buzz, and a few loose ticks. 100 beats a minute
  Dice d(12); Tape t(n); const double beat = .6;
  for (int k = 0; k < int(n / kHz / beat + .5); ++k) {
    double at = k * beat, gap = .03 * (.4 + d()); const bool up = d() < .5; const int many = 5 + int(22 * d()); const double hz = d.log(1500, 7000);
    if (k % 4 == 3) continue;
    for (int i = 0; i < many; ++i) { const double level = (.25 + .75 * d()) * (i ? .55 : 1); Knock(&t, &d, at, hz * (.9 + .2 * d()), 1.2, .00015 + .0003 * d(), 1.2 * level); Ring(&t, at, hz * .31, .0012, .2 * level); at += gap; gap *= up ? .9 : 1.12; if (gap < .0035) gap = .0035; if (at > (k + 1) * beat) break; }
  }
  for (int i = 0; i < n / 9000; ++i) Knock(&t, &d, d() * n / kHz, d.log(3000, 9000), 1, .00012, .5 * d() * d());
  return t;
}
Tape Ice(int n) {      // a frozen lake: high tones run through the sheet faster than low ones, so that each crack comes as a falling chirp
  Dice d(13); Band a; Tape t = Endless(n, [&] { return .015f * a(d.both(), 160, .7f, false); });
  for (int k = 0; k < n / 42000; ++k) {
    const int from = int(d() * n), many = int((.12 + .5 * d()) * kHz); const double far = .0025 + .012 * d() * d(), level = .15 + .5 * d();
    double phase = 0;
    for (int i = 0; i < many; ++i) { const double s = i / kHz + far * .09, hz = std::min(9000.0, 110 + 1000 * pow(far / s, 2) * 60); phase += hz / kHz; const double e = std::min(1.0, i / 60.0) * exp(-5.0 * i / many) * (1 - double(i) / many); t[(from + i) % n] += float(level * e * sin(kTwoPi * phase)); }
  }
  for (int k = 0; k < n / 60000; ++k) {      // and it splinters underfoot
    double at = d() * n / kHz; const int many = 12 + int(40 * d());
    for (int i = 0; i < many; ++i) { const double hz = d.log(1800, 9000), level = .7 * d() * d(); Knock(&t, &d, at, hz, 4, .0008 + .002 * d(), level); Ring(&t, at, hz * .7, .004, .12 * level); at += .018 * d() * d(); }
  }
  return t;
}

const struct { const char* name; double seconds; Tape (*make)(int n); } kTapes[kFirstTen + 3] = {
  { "WOOD", 12, Wood }, { "CLAY", 12, Clay }, { "CLOCKWORK", 8, Clockwork }, { "RAIN", 12, Rain }, { "FIRE", 13, Fire },
  { "WIND", 17, Wind }, { "VINYL", 10.8, Vinyl }, { "CHOIR", 16, Choir }, { "NUMBERS", 15, Numbers }, { "SHORTWAVE", 14, Shortwave },
  { "EMBERS", 14, Embers }, { "STATIC", 14.4, Static }, { "ICE", 16, Ice },
};

// Before and after each of the first ten: a recording, or -1 and less for the formulas after them.
const int kNew[kFirstTen][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { -1, 8 }, { 9, 10 }, { 11, 12 }, { 13, 14 }, { 15, -2 }, { -3, 16 } };
// Place i among all: the number of a recording, or ~ that of a formula.
int Which(int i, bool first_ten) { if (first_ten) return ~i; if (i % 3 == 1) return ~(i / 3); const int k = kNew[i / 3][i % 3 / 2]; return k < 0 ? ~(kFirstTen - 1 - k) : k; }

std::vector<int16_t> Make(int i) {
  const Tape t = kTapes[i].make(int(kTapes[i].seconds * kHz + .5));
  float peak = 1e-6f; double power = 0;
  for (float x : t) { peak = std::max(peak, fabsf(x)); power += double(x) * x; }
  const float gain = std::min((i < kFirstTen ? 1.8f : 6.0f) / peak, float(.16 / sqrt(power / t.size() + 1e-12)));      // about as loud as each other. Short peaks are rounded off
  std::vector<int16_t> data(t.size());
  for (size_t k = 0; k < t.size(); ++k) { const float y = fabsf(t[k] * gain); data[k] = int16_t(lrintf(copysignf(y < .5f ? y : .5f + .45f * tanhf((y - .5f) / .45f), t[k]) * 32767)); }
  return data;
}
Recording Ready(const std::vector<int16_t>& data, std::vector<int16_t>* smaller) { Recording r = { data.data(), int(data.size()), {} }; *smaller = Smaller(data.data(), int(data.size()), true); Point(&r, *smaller); return r; }
struct Ten {
  std::vector<int16_t> data[kFirstTen], smaller[kFirstTen]; StationSet set;
  Ten() { RadioStartup(); for (int i = 0; i < kFirstTen; ++i) { data[i] = Make(i); set.at[i] = Ready(data[i], &smaller[i]); } set.count = kFirstTen; }
};
const Ten& First() { static const Ten* const ten = new Ten; return *ten; }
struct All {
  std::vector<int16_t> data[kBuiltIn], smaller[kBuiltIn]; StationSet set;
  All() {
    for (int i = 0; i < kBuiltIn; ++i) {
      const int k = Which(i, false);
      if (i % 3 == 1) { set.at[i] = First().set.at[i / 3]; continue; }
      data[i] = k < 0 ? Make(~k) : Unpack(k);
      set.at[i] = Ready(data[i], &smaller[i]);
    }
    set.count = kBuiltIn;
  }
};

// The sets after the first: recordings only, in the order of tools/chamber.py and tools/voices.py.
const int kFirstVoice = kRecordings + kChamber + kPianos + kDrumKits, kFirstSoul = kFirstVoice + kVoices, kFirstNature = kFirstSoul + kSoul;
struct Row {
  std::vector<int16_t> data[StationSet::kMax], smaller[StationSet::kMax]; StationSet set;
  Row(int first, int count) { for (int i = 0; i < count; ++i) { data[i] = Unpack(first + i); set.at[i] = Ready(data[i], &smaller[i]); } set.count = count; }
};

}  // namespace

// Station i of a whole list, as a place in one of its pieces.
enum { NATURE = 100 };
static void Piece(int* i, int* which) {
  if (IsDial(*which)) { *i = (*which == SET_ALL ? kDial : *which == SET_44 ? kDial44 : kDial46)[*i].from; if (*i >= kStations53) { *i -= kStations53; *which = NATURE; return; } *which = SET_53; }
  if (*which != SET_53) return;
  for (int k = 0; k < kStations53; ++k) if (kWasAt[k] == *i) { *i = k; break; }
  for (int set : { SET_FIRST_30, SET_CHAMBER, SET_VOICES, SET_SOUL }) { *which = set; if (*i < StationsOf(set)) return; *i -= StationsOf(set); }
}
static int RecordingOf(int i, int which) { return which == NATURE ? kFirstNature + i : which == SET_CHAMBER ? kRecordings + i : which == SET_VOICES ? kFirstVoice + i : which == SET_SOUL ? kFirstSoul + i : Which(i, which == SET_FIRST_TEN); }
const char* BuiltInName(int i, int which) { if (which == SET_ALL) for (const StationName& n : kRenamed) if (n.place == i) return n.name; Piece(&i, &which); const int k = RecordingOf(i, which); return k < 0 ? kTapes[~k].name : RecordingName(k); }
int BuiltInLength(int i, int which) { Piece(&i, &which); const int k = RecordingOf(i, which); return k < 0 ? int(kTapes[~k].seconds * kHz + .5) : RecordingLength(k); }
const StationSet& BuiltInStations(int which) {
  if (which == SET_FIRST_TEN) return First().set;
  if (which == SET_CHAMBER) { static const Row* const chamber = new Row(kRecordings, kChamber); return chamber->set; }
  if (which == SET_VOICES) { static const Row* const voices = new Row(kFirstVoice, kVoices); return voices->set; }
  if (which == SET_SOUL) { static const Row* const soul = new Row(kFirstSoul, kSoul); return soul->set; }
  if (which == SET_FIRST_30) { static const All* const all = new All; return all->set; }
  if (IsDial(which)) {      // the same memory as the 53, and what is new
    static const struct Dials { StationSet now, second, first; } * const dials = [] {
      RadioStartup();
      auto later = std::async(std::launch::async, [] { return new Row(kFirstNature, kNature + kSceneTakes + kGospel); });
      const StationSet& was = BuiltInStations(SET_53); const StationSet& born = later.get()->set;
      Dials* const d = new Dials;
      const auto Fill = [&](StationSet* s, const StationKey* keys, int count) {
        s->count = count; s->arrives = true;
        for (int i = 0; i < count; ++i) { const int k = keys[i].from; s->at[i] = k < kStations53 ? was.at[k] : born.at[k - kStations53]; s->tune[i] = keys[i].cents ? float(pow(2, keys[i].cents / 1200.0)) : 1; }
      };
      Fill(&d->now, kDial, kAllStations); Fill(&d->first, kDial46, kStations46); Fill(&d->second, kDial44, kStations44);
      const auto Weather = [](StationSet* s, const StationKey* keys, int set) { s->weather = true; for (int i = 0; i + 1 < s->count; ++i) if (keys[i].mode != 'n' && keys[i + 1].mode != 'n') s->bed[i] = SceneOf(i, set).bed; };
      Weather(&d->now, kDial, SET_ALL); Weather(&d->second, kDial44, SET_44);
      return d;
    }();
    return which == SET_ALL ? dials->now : which == SET_44 ? dials->second : dials->first;
  }
  // The 53 of an earlier list: the same memory as the pieces. They are unpacked side by side, so that it takes no longer than the first 30.
  static const StationSet* const whole = [] {
    RadioStartup();
    std::future<const StationSet*> later[3]; int n = 0;
    for (int set : { SET_CHAMBER, SET_VOICES, SET_SOUL }) later[n++] = std::async(std::launch::async, [set] { return &BuiltInStations(set); });
    const StationSet* piece[4] = { &BuiltInStations(SET_FIRST_30) }; for (int i = 0; i < 3; ++i) piece[i + 1] = later[i].get();
    StationSet* const s = new StationSet; for (const StationSet* p : piece) for (int i = 0; i < p->count; ++i) s->at[kWasAt[s->count++]] = p->at[i];
    return s;
  }();
  return *whole;
}

// ---- the pianos ----
const PianoSet& BuiltInPianos() {
  static_assert(kChamber == kChamberStations && kVoices == kVoiceStations && kSoul == kSoulStations && kNature == kNatureStations && kSceneTakes == kSceneStations && kGospel == kGospelStations, "one recording for each station");
  struct Made { std::vector<int16_t> data[kPianos + 1], smaller[kPianos][PianoSet::One::kMax], skins[PianoSet::kDrums][6]; PianoSet set; };
  static const Made* const made = [] {
    Made* const m = new Made;
    for (int i = 0; i < kPianos; ++i) {
      m->data[i] = Unpack(kRecordings + kChamber + i);
      int n; const Cut* const cuts = PianoCuts(i, &n);
      for (int k = 0; k < n; ++k) { PianoSet::Note note = { m->data[i].data() + cuts[k].at, cuts[k].length, cuts[k].key, {} }; if (i < 2) { std::vector<int16_t>& s = m->smaller[i][k]; s = Smaller(note.data, note.length, false); note.small[0] = s.data(); note.small[1] = s.data() + (note.length + 3) / 4; } if (i < 2) m->set.piano[i].at[k] = note; else m->set.wood[k] = note; }
      if (i < 2) m->set.piano[i].count = n;
    }
    std::vector<int16_t>& kit = m->data[kPianos]; kit = Unpack(kRecordings + kChamber + kPianos);
    int n; const Cut* const cuts = PianoCuts(kPianos, &n);
    for (int i = 0; i < n; ++i) {
      const int drum = int(cuts[i].key) / 8, hit = int(cuts[i].key) % 8; std::vector<int16_t>& s = m->skins[drum][hit];
      Recording r = { kit.data() + cuts[i].at, cuts[i].length, {} }; s = Smaller(r.data, r.length, false); Point(&r, s);
      m->set.drum[drum].at[hit / 2][hit % 2] = { r.data, r.length, 0, { r.small[0], r.small[1] } }; m->set.drum[drum].layers = std::max(m->set.drum[drum].layers, hit / 2 + 1);
    }
    return m;
  }();
  return made->set;
}

}  // namespace xxl
