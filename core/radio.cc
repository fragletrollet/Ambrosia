#include "core/radio.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

void RadioStartup() { ReaderStartup(); }

// ---- a radio ----
enum { kTurn = 480, kStep = 960, kHit = 48, kSeam = 240 };      // samples: from one place to another, from one station of today's dial to the next, where a note starts, and the step from the end to the beginning

// Where the end does not fit the beginning, a loop clicks: then it starts at the height of the end and slides to the real one. This
// says how far apart they are. A step like those the sound takes there anyway is none, and a good loop stays as it is.
static float Seam(const StationSet::Station& s) {
  if (s.length < 64) return 0;
  int most = 1;
  for (int i = 1; i < 24; ++i) most = std::max(most, std::max(abs(s.data[i] - s.data[i - 1]), abs(s.data[s.length - i] - s.data[s.length - i - 1])));
  const int step = s.data[s.length - 1] - s.data[0];
  return abs(step) > most + most / 2 ? step * (1 / 32768.0f) : 0;
}

// Loudness in pieces of 2 ms, every fourth sample. A hit is a piece where the next 10 ms are much louder than the 40 ms before it. What is
// loud beside the rest counts more, and what is far away less.
float NearestHit(const StationSet::Station& s, float start) {
  enum { kPiece = 96, kReach = 250, kBefore = 20, kAfter = 5, kAll = kBefore + 2 * kReach + kAfter };
  const int from = int(double(start) * s.length) / kPiece - kReach - kBefore;
  float e[kAll], most = 1;
  for (int i = 0; i < kAll; ++i) {
    const int at = (from + i) * kPiece;
    float sum = 1;
    if (at >= 0 && at + kPiece <= s.length) for (int j = 0; j < kPiece; j += 4) sum += float(s.data[at + j]) * s.data[at + j];
    e[i] = sum; most = std::max(most, sum);
  }
  float best = -1e9f; int found = -1;
  for (int i = kBefore; i < kBefore + 2 * kReach; ++i) {
    if (from + i < 0 || e[i] < 4 * e[i - 1]) continue;       // it has to begin right here
    float before = 1, after = 1;
    for (int j = 1; j <= kBefore; ++j) before = std::max(before, e[i - j]);
    for (int j = 0; j < kAfter; ++j) after = std::max(after, e[i + j]);
    const float jump = std::min(25.0f, 10 * log10f(after / before)), score = jump + .7f * 10 * log10f(after / most) - 12 * fabsf(float(i - kBefore - kReach)) / kReach;
    if (jump > 6 && score > best) { best = score; found = i; }
  }
  if (found < 0) return start;                               // a steady sound has none
  return std::max(0, (from + found) * kPiece - 96) / float(std::max(1, s.length));      // 2 ms early, for the fade at the start of a note
}

void Radio::Init(uint32_t seed) {
  memset(this, 0, sizeof(*this));
  RadioStartup();
  seed_ = seed; tuning_ = .5f; slow_ = slow_to_ = 0; dial_ = -9;
}
void Radio::Forget() { has_ = fading_ = near_ = false; way_ = 0; dial_ = -9; tail_ = last_; }

double Radio::Wrap(double x, int length) { if (x >= length) x -= floor(x / length) * length; return x < length ? x : 0; }
double Radio::Place(const StationSet& set, int s, float start) const {
  const int n = set.at[s].length;
  const double at = double(start) * n + (plays_ == PLAYS_ON ? on_ : since_) * set.tune[s];
  return plays_ == PLAYS_ONCE || plays_ == PLAYS_HIT ? std::min(at, double(n)) : n ? Wrap(at, n) : 0;
}
void Radio::Move(const StationSet& set, int station, float start, int fade, bool sudden) {
  if (fading_) tail_ += last_;      // what still faded is let go of softly
  const bool had = has_ && !(fading_ && sudden);
  old_ = now_; fading_ = true; fade_ = left_ = fade; sudden_ = sudden;
  if (!had) old_.over = true;
  const double at = Place(set, station, start);
  const double clock = (plays_ == PLAYS_ON ? on_ : since_) * set.tune[station];
  now_ = { station, start, at, false, double(start) * set.at[station].length + clock >= set.at[station].length ? Seam(set.at[station]) : 0 };
  has_ = true;
}
float Radio::Read(const StationSet& set, Head* h, double step) const {
  const StationSet::Station& s = set.at[h->station];
  if (h->over || !s.length) return 0;
  step *= set.tune[h->station];
  const bool once = plays_ == PLAYS_ONCE || plays_ == PLAYS_HIT;
  if (h->at >= s.length) { if (once) { h->over = true; return 0; } h->at = Wrap(h->at, s.length); h->step = Seam(s); }
  float x = ReadAt(s, h->at, step, !once);
  const int seam = std::min(int(kSeam), s.length / 4);
  if (h->step != 0 && h->at < seam) { const float u = 1 - float(h->at) / seam; x += h->step * u * u; }
  h->at += step;
  return x;
}

static inline float Smooth(float u) { return u <= 0 ? 0 : u >= 1 ? 1 : u * u * (3 - 2 * u); }

void Radio::Process(const StationSet& set, const RadioKnobs& k, bool restart, bool heard, float* out) {
  const double step = exp2(std::max(-60.0f, std::min(60.0f, k.speed)) * (1 / 12.0));
  const double exact = fabs(k.speed) < 1e-4f ? 1 : step;
  const bool other = k.plays != plays_;
  plays_ = k.plays;
  if (restart) since_ = 0;
  if (!heard || !heard_ || restart) step_ = exact;
  const double turn = (exact - step_) * (1.0 / kBlock), first = step_;      // the speed moves with every sample, so that a fast vibrato has no stairs
  const auto clock = [&] { const double far = kBlock * first + turn * (kBlock * (kBlock + 1) / 2); on_ += far; since_ += far; step_ = exact; };
  if (!heard) { std::fill(out, out + kBlock, 0.0f); heard_ = has_ = fading_ = false; tail_ = last_ = 0; tuning_ = k.tuning; near_ = false; way_ = 0; dial_ = -9; clock(); return; }
  // The needle. The inner half of a station is clean, and then the next one comes nearer, until both are as far away.
  const float way0 = way_;
  int station = StationSet::Place(k.station, set.count), beside = -1;
  if (set.arrives && set.count > 1) {
    const double to = std::max(0.0, std::min(double(k.station) * set.count, set.count - 1e-3));
    dial_ = fabs(to - dial_) < .6 ? dial_ + (set.weather ? .03 : .012) * (to - dial_) : to;      // a hand goes in small steps: 8 ms, 20 with an earlier list. A step of the sequencer jumps
    if (fabs(to - dial_) < 1e-4) dial_ = to;
    station = int(dial_);
    const float off = float(dial_) - station - .5f;
    way_ = std::min(1.0f, std::max(0.0f, 4 * fabsf(off) - 1));
    if ((station == 0 && off < 0) || (station == set.count - 1 && off > 0)) way_ = 0;      // the ends of the dial
    if (way_ > 0) beside = station + (off < 0 ? -1 : 1);
    // Over the middle: they change places, and nothing is heard of it.
    if (near_ && has_ && !fading_ && beside_.station == station && way0 > .5f) { const Head h = now_; now_ = beside_; now_.start = k.start; beside_ = h; }
  }
  if (!set.count) has_ = false;
  else {
    if (plays_ == PLAYS_HIT) {        // the hit is looked for when the note starts, and stays
      if (restart || !heard_ || !has_ || other || (!fading_ && station != now_.station)) Move(set, station, NearestHit(set.at[station], k.start), kHit, true);
    }
    else if (!heard_ || !has_) Move(set, station, k.start, kHit, true);
    else if (restart && plays_ != PLAYS_ON) Move(set, station, k.start, kHit, true);
    else if (!fading_ && (station != now_.station || other || fabsf(k.start - now_.start) * set.at[station].length > 32)) Move(set, station, k.start, set.weather ? kStep : kTurn, false);
  }
  heard_ = true;
  const bool between = (way0 > 0 || way_ > 0) && has_;
  if (beside >= 0 && (!near_ || beside_.station != beside || beside_.over)) { beside_ = { beside, k.start, Place(set, beside, k.start), false, 0 }; beside_.over = false; if (beside_.at >= set.at[beside].length) beside_.at = 0; near_ = true; }
  if (!between) near_ = false;
  const int low = beside >= 0 ? std::min(station, beside) : near_ ? std::min(now_.station, beside_.station) : 0, bed = set.weather && between ? set.bed[low] : -1;
  if (bed >= 0 && (bed_.station != bed || bed_.over)) bed_ = { bed, 0, set.at[bed].length ? Wrap(on_, set.at[bed].length) : 0, false, 0 };      // it goes on while nobody listens

  // From the dial: how far off the station is, and to which side.
  const float from = tuning_; tuning_ = k.tuning;
  const float off0 = fabsf(2 * from - 1), off1 = fabsf(2 * tuning_ - 1);
  float u0 = std::max(0.0f, (off0 - .1f) / .9f), u1 = std::max(0.0f, (off1 - .1f) / .9f);
  if (between) { u0 *= 1 - Smooth(way0); u1 *= 1 - Smooth(way_); }      // MORPH belongs to the station: halfway to another it has no say
  const bool away = u0 > 0 || u1 > 0;
  if (away && set.count > 1) {
    const int side = tuning_ < .5f ? -1 : 1, near = ((has_ ? now_.station : 0) + side + set.count) % set.count;
    if (side != side_ || near != next_.station || next_.over) {
      const int n = set.at[near].length;
      next_ = { near, 0, n ? Wrap(on_ * set.tune[near], n) : 0, false, 0 }; side_ = side;
    }
  } else side_ = 0;
  if (Noise() > .996f) slow_to_ = fabsf(Noise());      // the signal fades, about fifteen times a second at most

  const float hiss = set.weather ? .15f : .45f;      // darker today
  for (int i = 0; i < kBlock; ++i) {
    float x = 0;
    const double speed = turn == 0 ? exact : first + turn * (i + 1);
    if (has_) {
      x = Read(set, &now_, speed);
      if (fading_) {
        const float t = 1 - float(left_) / fade_;
        const float was = old_.over ? 0 : Read(set, &old_, speed);
        float in, go;
        if (sudden_) { go = 1 - t; in = now_.start == 0 && plays_ != PLAYS_ON ? 1 : t; }      // the very beginning of a recording keeps its attack
        else { in = sinf(t * 1.5707963f); go = cosf(t * 1.5707963f); }
        x = in * x + go * was;
        last_ = go * was;
        if (!--left_) fading_ = false;
      }
    }
    if (away) {
      const float w = (i + 1) * (1.0f / kBlock), u = u0 + w * (u1 - u0);
      slow_ += .0006f * (slow_to_ - slow_);
      const float there = set.arrives && side_ ? Smooth((u - .7f) / .3f) : 0;      // at the far end it is the station before or after that is tuned in
      float own = (1 - .9f * Smooth(u * 1.05f)) * (1 - .7f * u * slow_), bleed = .6f * Smooth((u - .3f) / .7f), fades = .4f + .6f * slow_;
      if (there > 0) { own *= 1 - .7f * there; bleed += there * (.9f - bleed); fades += there * (1 - fades); }
      float y = own * x;
      if (side_ && bleed > 0) { bool over = next_.over; const int plays = plays_; plays_ = PLAYS_ON; y += bleed * fades * Read(set, &next_, speed); plays_ = plays; next_.over = over; }
      else if (side_) next_.at += speed * set.tune[next_.station];
      // A small, narrow receiver: the further off, the less treble and bass.
      float top = .9f - .68f * Smooth(u * 1.5f), thin = Smooth(2 * u); if (there > 0) { top += there * (.9f - top); thin *= 1 - .8f * there; }
      low_[0] += top * (y - low_[0]); low_[1] += top * (low_[0] - low_[1]);
      high_ += .03f * (low_[1] - high_);
      const float narrow = low_[1] - high_ * thin;
      const float blend = std::min(1.0f, 8 * u);
      y = y + blend * (1.3f * narrow / (1 + .3f * fabsf(narrow)) - y);
      const float n = Noise();
      hiss_ += hiss * (n - hiss_);
      if (Noise() > 1 - .0012f * u) crackle_ = Noise();
      crackle_ *= .96f;
      whistle_ += (150 + 3200 * u * u) * (1.0f / 48000); if (whistle_ >= 1) whistle_ -= 1;
      const float less = 1 - .9f * there, low_end = set.weather ? 1 - Smooth(4 * u - .6f) : 1;      // today only the low end of the whistle, up to 600 Hz
      x = y + less * .3f * Smooth(1.3f * u) * hiss_ + less * .5f * u * crackle_ + .05f * Smooth(4 * u) * (1 - Smooth(u)) * low_end * sinf(6.2831853f * whistle_);
    }
    if (between) {
      const float w = way0 + (i + 1) * (1.0f / kBlock) * (way_ - way0), deep = Smooth(w), fades = 1 - .45f * w * slow2_;
      if (!away) slow_ += .0006f * (slow_to_ - slow_);
      slow2_ += .0006f * (slow_to_ - slow2_);
      if (set.weather) {      // one gives way to the other, darker on the way, and not every pair as dark
        static const float dark[4] = { .7f, .45f, .8f, .58f };
        float y = cosf(.7853982f * w) * x, under = 0; const int plays = plays_; plays_ = PLAYS_ON;
        if (near_) y += sinf(.7853982f * w) * Read(set, &beside_, speed);
        if (bed >= 0) under = .5f * Smooth(2.5f * w) * Read(set, &bed_, speed);
        plays_ = plays;
        const float top = .95f - dark[low & 3] * deep;
        low2_[0] += top * (y - low2_[0]); low2_[1] += top * (low2_[0] - low2_[1]);
        x = (1 - .2f * w * slow2_) * (y + std::min(1.0f, 8 * w) * (low2_[1] - y)) + under;
      } else {
      float y = (1 - .42f * deep) * x;
      if (near_) { const int plays = plays_; plays_ = PLAYS_ON; y += .58f * Smooth((w - .2f) / .8f) * Read(set, &beside_, speed); plays_ = plays; }
      y *= fades;
      const float top = .9f - .5f * deep;      // a narrow receiver, as with MORPH
      low2_[0] += top * (y - low2_[0]); low2_[1] += top * (low2_[0] - low2_[1]); high2_ += .03f * (low2_[1] - high2_);
      y += std::min(1.0f, 8 * w) * (1.15f * (low2_[1] - .8f * deep * high2_) - y);
      const float n = Noise();
      hiss_ += .45f * (n - hiss_);
      if (Noise() > 1 - .0008f * w) crackle2_ = Noise();
      crackle2_ *= .96f;
      whistle2_ += (2400 - 2100 * w) * (1.0f / 48000); if (whistle2_ >= 1) whistle2_ -= 1;      // the two carriers beat against each other, lower the nearer the middle
      x = y + .17f * deep * hiss_ + .35f * w * crackle2_ + .03f * Smooth(3 * w) * (1 - Smooth(w)) * sinf(6.2831853f * whistle2_);
      }
    }
    if (!fading_) last_ = x;
    if (tail_ != 0) { x += tail_; tail_ *= .97f; if (fabsf(tail_) < 1e-5f) tail_ = 0; }
    out[i] = x;
  }
  clock();
}

// ---- names of the recordings of a song ----
static const struct { int set, count, first; const char* word; } kSets[] = { { SET_ALL, kAllStations, 0, "*82" }, { SET_44, kStations44, 0, "*44" }, { SET_46, kStations46, 0, "*46" }, { SET_53, kStations53, 0, "*53" }, { SET_FIRST_TEN, kFirstTen, 0, "" }, { SET_FIRST_30, kBuiltIn, 0, "*" },
  { SET_CHAMBER, kChamberStations, kBuiltIn, "*CHAMBER" }, { SET_VOICES, kVoiceStations, kBuiltIn + kChamberStations, "*VOICES" }, { SET_SOUL, kSoulStations, kBuiltIn + kChamberStations + kVoiceStations, "*SOUL" } };
static const auto& SetOf(int set) { for (const auto& s : kSets) if (s.set == set) return s; return kSets[0]; }
int StationsOf(int set) { return SetOf(set).count; }
static const StationKey* DialOf(int set) { return set == SET_ALL ? kDial : set == SET_44 ? kDial44 : set == SET_46 ? kDial46 : nullptr; }
static const unsigned char* NowIn(int set) { return set == SET_ALL ? kNow : set == SET_44 ? kNow44 : kNow46; }
// Which of all sources, and how far it is moved there.
static int Source(float h, int set, int* cents = nullptr) {
  const int i = StationSet::Place(h, StationsOf(set));
  if (const StationKey* d = DialOf(set)) { if (cents) *cents = d[i].cents; return d[i].from; }
  if (cents) *cents = 0;
  return set == SET_53 ? i : int(kWasAt[set == SET_FIRST_TEN ? 3 * i + 1 : SetOf(set).first + i]);
}
float InAllStations(float h, int set, int to) {
  if (set == to) return h;
  const int n = StationsOf(set), was = Source(h, set);
  if (IsDial(to)) return ((NowIn(to)[was] & ~kGone) + .5f) / StationsOf(to);      // the middle: a dial is clean only there
  return ((was < kStations53 ? was : int(kLike53[was - kStations53])) + std::max(.001f, std::min(.99f, h * n - StationSet::Place(h, n)))) / StationsOf(to);
}
bool StillThere(float h, int set, int to) {
  if (set == to) return true;
  int cents; const int was = Source(h, set, &cents);
  if (!IsDial(to)) return was < kStations53 && !cents;
  const int k = NowIn(to)[was]; return !(k & kGone) && DialOf(to)[k].cents == cents;
}
std::string KeyOf(int i, int set) {
  static const char* const notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
  const StationKey& k = DialOf(set)[i];
  return k.root < 0 ? "" : std::string(notes[k.root]) + (k.mode == 'M' ? " MAJ" : k.mode == 'm' ? " MIN" : "");
}
const Scene* Scenes(int set, int* count) {
  if (set == SET_ALL) { *count = kNumBanks; return kScenes; }
  *count = 8; return set == SET_44 ? kScenes44 : kScenes46;
}
int JourneyOf(int i, int set) { int n, at = 0; const Scene* const s = Scenes(set, &n); while (at + 1 < n && i >= s[at + 1].first) ++at; return at; }
const Scene& SceneOf(int i, int set) { int n; return Scenes(set, &n)[JourneyOf(i, set)]; }
std::string WriteStations(const StationList& l) {
  if (l.files.empty()) return SetOf(l.set).word;
  std::string s = l.folder;
  for (const std::string& f : l.files) s += '\t' + f;
  return s;
}
StationList ReadStations(const std::string& text) {
  StationList l;
  size_t at = text.find('\t');
  if (at == std::string::npos) {
    l.set = text.empty() || text[0] != '*' ? SET_FIRST_TEN : SET_ALL;
    for (const auto& k : kSets) if (text == k.word) l.set = k.set;
    return l;
  }
  l.folder = text.substr(0, at);
  while (at != std::string::npos && l.files.size() < StationSet::kFiles) {
    const size_t end = text.find('\t', at + 1);
    std::string f = text.substr(at + 1, end == std::string::npos ? end : end - at - 1);
    while (!f.empty() && (f.back() == '\n' || f.back() == '\r')) f.pop_back();
    // Names only: a song from somebody else must not point to other places on the disk.
    if (!f.empty() && f.find_first_of("/\\:") == std::string::npos && f != "..") l.files.push_back(f);
    at = end;
  }
  if (l.folder.find_first_of("/\\:") != std::string::npos || l.folder == "..") l = StationList();
  return l;
}

}  // namespace xxl
