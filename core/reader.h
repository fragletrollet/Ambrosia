// Reads a recording at any place and any speed: what a sample player does between two samples. Clean from standstill to 32 times the speed:
// slowed down, no mirrored treble appears above the real one; speeded up, what would pass 24 kHz goes away instead of coming back as false tones.
// 48 points, 192 at most. Above four times the speed it reads a smaller copy, which costs the memory 31 % more.
#pragma once
#include <cstdint>
#include <vector>

namespace xxl {

const int kCopies = 2;                                 // with every fourth and every sixteenth sample
struct Recording { const int16_t* data; int length; const int16_t* small[kCopies]; };      // small: nullptr, and above four times the speed there are false tones

void ReaderStartup();                                  // works out the tables, once, before anything else here
// round: what comes after the end is the beginning, otherwise silence.
float ReadAt(const Recording& r, double at, double step, bool round);
// The smaller copies, one after the other. Not for the audio thread. Point(): where they begin in it.
std::vector<int16_t> Smaller(const int16_t* data, int length, bool round);
void Point(Recording* r, const std::vector<int16_t>& smaller);
// Any sample rate to 48 kHz. Not for the audio thread. Returns how many samples were written, `room` at most.
int To48k(const float* in, int length, double rate, int16_t* out, int room);

}  // namespace xxl
