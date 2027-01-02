// Two radios that all voices share, in the spirit of Music Thing's Radio Music: recordings that play from memory, never from
// a card. An oscillator with the model RADIO hears one of them, as a module that is multed into several channels hears it.
// Speed, station, start and tuning therefore belong to the radio and not to the note. The voice that started last, of those
// whose oscillator has the dial, sets them.
// No memory allocation, no files and no plugin code: whoever owns the engine brings the recordings. 48 kHz, blocks of 12.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "core/dial.h"
#include "core/modulation.h"
#include "core/reader.h"

namespace xxl {

const int kNumRadios = 2;
const int kStationSamples = 64 * 1024 * 1024 / 2;      // what the recordings in use may take: the 64 MB planned for a voice card, 11.7 minutes. The built-in list is longer than that: the plugin has all of it in memory, a voice card loads the stations its patch can reach

struct StationSet {
  enum { kMax = 96, kFiles = 32 };                     // of a folder no more than kFiles
  typedef Recording Station; Station at[kMax];      // 48 kHz, one channel. length 0: nothing but static
  int count = 0;
  float tune[kMax];                                   // how fast each plays at speed 0
  bool arrives = false;                                // a dial: between two stations both are heard. And at the far ends of MORPH the neighbour is there without static
  bool weather = false; signed char bed[kMax];         // the dial of today: no static and no whistle between two stations, but this third one under them, -1 for none. The first dial has them
  StationSet() { for (float& t : tune) t = 1; for (signed char& b : bed) b = -1; }
  static int Place(float harmonics, int count) { const int i = int(harmonics * count); return i < 0 ? 0 : i >= count ? (count ? count - 1 : 0) : i; }
};

enum { PLAYS_ON, PLAYS_LOOP, PLAYS_ONCE, PLAYS_HIT, kNumPlays };  // runs on unheard; from START with each note, round and round; the same, to the end and then silence; as ONCE, but from the clearest hit near START
struct RadioKnobs {
  float station, start, tuning;                        // 0..1. tuning: clean in the middle
  float speed;                                         // semitones, 0 = as recorded
  int plays;
};
// What an oscillator with the model RADIO wants.
struct RadioWish { int radio; bool dial, restart; RadioKnobs knobs; };      // radio 0: it plays something else

// Where the clearest hit within half a second of `start` begins, 0 to 1: loud after quiet. About 12,000 reads, once per note: 10 us on a
// PC, but on the voice card it has to be spread over some blocks, or worked out when the recordings are loaded.
float NearestHit(const StationSet::Station& s, float start);

class Radio {
 public:
  void Init(uint32_t seed);
  // After the recordings have changed. The old ones are not read again.
  void Forget();
  // kBlock samples. Unheard it only counts the time.
  void Process(const StationSet& set, const RadioKnobs& k, bool restart, bool heard, float* out);
 private:
  struct Head { int station; float start; double at; bool over; float step; };      // at: samples from the beginning. step: see Seam, 0 before it has passed the end
  static double Wrap(double x, int length);
  double Place(const StationSet& set, int station, float start) const;
  void Move(const StationSet& set, int station, float start, int fade, bool sudden);
  float Read(const StationSet& set, Head* h, double step) const;
  float Noise() { seed_ = seed_ * 1664525u + 1013904223u; return float(int32_t(seed_)) * (1.0f / 2147483648.0f); }

  double step_;                  // the speed at the end of the last block
  double on_, since_;            // samples played: all the time, and since the last note
  Head now_, old_, next_;        // next_: the neighbour that MORPH lets in
  Head beside_, bed_; bool near_;      // the one that the dial comes near to, and the weather under both
  double dial_; float way_, low2_[2], high2_, whistle2_, slow2_, crackle2_;      // dial_: where the needle is, in stations. way_: 0 in the clean half of a station, 1 halfway to the next
  bool has_, fading_, heard_; int fade_, left_; bool sudden_;
  int plays_, side_;
  float tuning_, tail_, last_;
  float low_[2], high_, hiss_, crackle_, slow_, slow_to_, whistle_;
  uint32_t seed_;
};

void RadioStartup();                                   // works out the tables of the reader, once, before anything else here

// ---- the recordings that are built in: made by formula, or CC0 recordings (core/recordings.h) ----
// The first list had ten. Each of them now has one relative before it and one after, so that the middle of its old place on
// the dial is still the middle of its place. Songs made with it go on with the first ten alone.
// SET_ALL is the list of today: all 82 stations, in the order of core/dial.h. Before it there was SET_44, before that SET_46, the first that is a dial, and before it SET_53. Before that there were four sets: the 30, low strings and wires, people, and singers.
// Songs made with one of them keep it, until somebody asks for the whole list.
enum { SET_ALL, SET_53, SET_FIRST_TEN, SET_CHAMBER, SET_VOICES, SET_SOUL, SET_FIRST_30, SET_46, SET_44 };
const int kFirstTen = 10, kBuiltIn = 30, kChamberStations = 12, kVoiceStations = 5, kSoulStations = 6, kNatureStations = 10, kSceneStations = 12, kGospelStations = 7;      // what has been given out never changes: songs count on its places
static_assert(kSources == kStations53 + kNatureStations + kSceneStations + kGospelStations && kStations53 == kBuiltIn + kChamberStations + kVoiceStations + kSoulStations, "every station has its place");
int StationsOf(int set);                               // how many
inline bool IsDial(int set) { return set == SET_ALL || set == SET_44 || set == SET_46; }      // HARMONICS glides from one station to the next, and all are in tune
int JourneyOf(int i, int set = SET_ALL);               // which bank station i of a dial is in
const Scene& SceneOf(int i, int set = SET_ALL);        // the same with its name
const Scene* Scenes(int set, int* count);              // all banks of a dial
float InAllStations(float harmonics, int set, int to = SET_ALL);      // the same station in the list `to`, in a dial its middle. One that is gone: the one most like it
bool StillThere(float harmonics, int set, int to = SET_ALL);      // `to` has the very same station, in the list of today also at the same speed
std::string KeyOf(int i, int set = SET_ALL);           // of station i of a dial: "D MIN", "F", or nothing
const char* BuiltInName(int i, int which = SET_ALL);
int BuiltInLength(int i, int which = SET_ALL);         // samples
// All of them. Made at the first call, which takes a moment: never on the audio thread.
const StationSet& BuiltInStations(int which = SET_ALL);

// Which recordings a song has: a folder and the files in it, by name. The recordings themselves are too long to go along.
// No files: those that are built in.
struct StationList {
  std::string folder; std::vector<std::string> files;
  int set = SET_ALL;                                   // no files: which of those that are built in. SET_FIRST_TEN: only the first list
  int Count() const { return files.empty() ? StationsOf(set) : int(files.size()); }
  bool Older() const { return files.empty() && set != SET_ALL; }
  bool operator==(const StationList& o) const { return folder == o.folder && files == o.files && set == o.set; }
};
std::string WriteStations(const StationList& l);       // one line of text. Those that are built in: "*82". Older: "*44", "*46", "*53", "*" for the first 30, "*CHAMBER", "*VOICES", "*SOUL", or nothing for the first ten
StationList ReadStations(const std::string& text);

}  // namespace xxl
