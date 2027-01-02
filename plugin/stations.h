// The user's own recordings for RADIO: sound files in the folder Radio of the preset folder, or in folders inside it.
// WAV files with any number of channels and any rate, and the RAW files of a Radio Music card (16 bits, one channel, 44.1 kHz).
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "core/radio.h"

namespace stations {
std::vector<std::string> Folders();                         // that have such files. "": the folder Radio itself
xxl::StationList Fill(const std::string& folder);           // its first files, in alphabetical order
struct Sizes { std::vector<int> length; bool cut; int missing; };      // samples as they are loaded. cut: some were too long to fit
Sizes Measure(const xxl::StationList& list);                // reads only the beginnings of the files
struct Loaded { xxl::StationSet set; std::vector<std::vector<int16_t>> data, smaller; };
// Into memory, all of it. Takes up to some seconds: never on the audio thread. Null if stop became true on the way.
std::shared_ptr<Loaded> Load(const xxl::StationList& list, const std::atomic<bool>* stop = nullptr);
}
