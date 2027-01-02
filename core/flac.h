// Unpacks FLAC with one channel and 16 bits: what the recordings that are built in are packed with. Written from the description of the
// format, RFC 9639. Nothing is lost by it. Only for files of our own: it checks their numbers, but is no player for files from anywhere.
#pragma once
#include <cstdint>
#include <vector>

namespace xxl {
// Empty if it isn't what it should be.
std::vector<int16_t> UnpackFlac(const unsigned char* data, unsigned size);
}
