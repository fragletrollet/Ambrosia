// Presets as text: one line per parameter, by its symbol, so that files survive new versions and can be read by people.
// No plugin code in here: the same files are meant for the hardware's SD card.
#pragma once
#include <string>

#include "core/pattern.h"

namespace xxl {

const int kMaxName = 20;                                   // letters in a name, what fits on the display

std::string WriteSound(const float* host, int part);       // the sound of one part, with effects and master EQ
std::string WriteSetup(const float* host, const Bank& bank);      // all parts, patterns and effects
// Changes host and returns true only if the text is a whole preset of that kind.
bool ReadSound(const std::string& text, int part, float* host);      // effects only change with part 1
bool ReadSetup(const std::string& text, float* host, Bank* bank);      // files from before 0.12 too
// A name that all computers and memory cards accept as a file name. Empty if nothing is left.
std::string CleanName(const std::string& name);
bool SameName(const std::string& a, const std::string& b);           // file systems often ignore capitals
}
