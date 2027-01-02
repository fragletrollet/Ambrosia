// Presets as text: one line per parameter, by its symbol, so that files survive new versions and can be read by people.
// No plugin code in here: the same files are meant for the hardware's SD card.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "core/pattern.h"
#include "core/radio.h"
#include "core/wavetable.h"

namespace xxl {

const int kMaxName = 20;                                   // letters in a name, what fits on the display

// A wavetable bank from a file of the user, which goes along with the song. As text: base64, a space, the name.
struct WaveFile { std::string name; std::vector<int16_t> raw; };
struct Waves { std::shared_ptr<const WaveFile> at[WaveSet::kMax]; };       // null: the bank that is built in
std::string WriteWave(const WaveFile& w);
bool ReadWave(const std::string& text, WaveFile* w);                 // the text above
bool ReadWave(const std::string& file, const std::string& name, WaveFile* w);      // a WAV file

std::string WriteSound(const float* host, int part, const StationList& stations = StationList());       // the sound of one part, with effects and master EQ
std::string WriteSetup(const float* host, const Bank& bank, const Waves& waves = Waves(), const StationList& stations = StationList());      // all parts, patterns and effects
std::string WriteChanges(const float* host, const Bank& bank);      // a setup too, without what has its normal value
// Changes host and returns true only if the text is a whole preset of that kind.
bool ReadSound(const std::string& text, int part, float* host, StationList* stations = nullptr);      // effects only change with part 1. stations: what RADIO had when it was saved
bool ReadSetup(const std::string& text, float* host, Bank* bank, Waves* waves = nullptr, StationList* stations = nullptr);      // files from before 0.12 too
// A part that was made with one of the older sets of stations, for the list of all of them: HARMONICS where an oscillator has RADIO, what the matrix
// does to it, and its values in the steps.
bool Drifts(const float* host, int part, const Bank* bank = nullptr);      // it turns MORPH away from the middle or goes through the stations: then it hears the static and the neighbours, which are others in every list
bool KeepsStations(const float* host, int part, int set, const Bank* bank = nullptr, int to = SET_ALL);      // all it listens to is in the list of today, just as it was. to: or in SET_53
// Which list a song gets when a sound made with the list `from` comes into this part. v: with the sound in it. all, song: the song before, and its list. ends: the other end of FRAME is there too. others: does somebody else listen?
int StationsWith(const float* v, int part, int from, const float* all, int song, const Bank& bank, bool ends, bool* others);
void ToAllStations(float* host, int part, int set, Bank* bank = nullptr, int to = SET_ALL);
// A name that all computers and memory cards accept as a file name. Empty if nothing is left.
std::string CleanName(const std::string& name);
bool SameName(const std::string& a, const std::string& b);           // file systems often ignore capitals
}
