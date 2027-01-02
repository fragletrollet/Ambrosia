// Recordings that are built into RADIO and PIANO, given away by others under CC0, packed as FLAC, so that nothing is lost.
// Where each of them comes from: licenses/. How they were cut: tools/foley.py and tools/chamber.py.
#pragma once
#include <cstdint>
#include <vector>

namespace xxl {
const int kRecordings = 17, kChamber = 12, kPianos = 3, kDrumKits = 1, kVoices = 5, kSoul = 6, kNature = 10, kSceneTakes = 12, kGospel = 7;      // foley for the first set of stations, the second set, the pianos with their wood, the drums, the third and the fourth set, NATURE, the birds and the weather, and SCENES. In this order
const int kAllRecordings = kRecordings + kChamber + kPianos + kDrumKits + kVoices + kSoul + kNature + kSceneTakes + kGospel;
struct Cut { float key; int at, length; };      // a note in the recording of a piano
const Cut* PianoCuts(int i, int* count);        // 3: the drums, key = drum * 8 + how hard * 2 + the take
const char* RecordingName(int i);
int RecordingLength(int i);                            // samples, 48 kHz, one channel
std::vector<int16_t> Unpack(int i);
}
