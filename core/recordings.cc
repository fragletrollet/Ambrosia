#include "core/recordings.h"

#include "core/flac.h"

#ifdef XXL_RECORDINGS_FILE      // one after the other in recordings.bin, in the Resources of the bundle this program is in
#include <dlfcn.h>
#include <cstdio>
#include <string>
static const unsigned kSizes[] = {
#include "recordings-data.inc"      // one number for each, made by dsp.cmake
};
#else
// Each file in core/recordings, as it is, with its beginning and its end.
#if defined(__APPLE__)
#define WHERE ".const_data\n"
#define BACK ".text\n"
#define END(i) ".alt_entry xxl_recording_end_" #i "\n"      // the linker may not move the end away from the beginning
#elif defined(_WIN32)
#define WHERE ".section .rdata,\"dr\"\n"
#define BACK ".text\n"
#else
#define WHERE ".pushsection .rodata\n"
#define BACK ".popsection\n"
#endif
#ifndef END
#define END(i)
#endif
#define RECORDING(i, file) \
  __asm__(WHERE ".balign 16\nxxl_recording_" #i ":\n.incbin \"" file "\"\n" END(i) "xxl_recording_end_" #i ":\n.byte 0\n" BACK); \
  extern "C" const unsigned char kPacked##i[] __asm__("xxl_recording_" #i); extern "C" const unsigned char kPackedEnd##i[] __asm__("xxl_recording_end_" #i);
#include "recordings-data.inc"      // one line for each, made by dsp.cmake
#endif

namespace xxl {

#ifdef XXL_RECORDINGS_FILE
#define PACKED(i) i
struct Place { int at; };
static std::vector<unsigned char> Packed(Place p) {
  long from = 0; for (int i = 0; i < p.at; ++i) from += kSizes[i];
  Dl_info self; if (!dladdr(reinterpret_cast<const void*>(&kSizes), &self) || !self.dli_fname) return {};
  std::string folder = self.dli_fname; const size_t cut = folder.rfind('/'); folder = cut == std::string::npos ? "." : folder.substr(0, cut);
  for (const char* where : { "/../Resources/recordings.bin", "/recordings.bin" }) if (FILE* f = fopen((folder + where).c_str(), "rb")) {
    std::vector<unsigned char> b(kSizes[p.at]); const bool all = !fseek(f, from, SEEK_SET) && fread(b.data(), 1, b.size(), f) == b.size(); fclose(f);
    if (all) return b;
  }
  return {};
}
#else
#define PACKED(i) { kPacked##i, kPackedEnd##i }
struct Place { const unsigned char* from; const unsigned char* to; };
#endif
static const struct { const char* name; int length; Place place; } kList[kAllRecordings] = {
#include "core/recordings/list.inc"
#include "core/recordings/chamber.inc"
  { "DRUMS", 4008814, PACKED(32) },
#include "core/recordings/voices.inc"
#include "core/recordings/soul.inc"
#include "core/recordings/nature.inc"
#include "core/recordings/scenes.inc"
#include "core/recordings/gospel.inc"
};
#include "core/recordings/pianos.inc"
#include "core/recordings/drums.inc"
const Cut* PianoCuts(int i, int* count) {
  const Cut* const all[] = { kGrand, kUpright, kWood, kKit }; const int n[] = { sizeof(kGrand) / sizeof(Cut), sizeof(kUpright) / sizeof(Cut), sizeof(kWood) / sizeof(Cut), sizeof(kKit) / sizeof(Cut) };
  *count = n[i]; return all[i];
}
const char* RecordingName(int i) { return kList[i].name; }
int RecordingLength(int i) { return kList[i].length; }
std::vector<int16_t> Unpack(int i) {
#ifdef XXL_RECORDINGS_FILE
  const std::vector<unsigned char> b = Packed(kList[i].place);
  std::vector<int16_t> t; if (!b.empty()) t = UnpackFlac(b.data(), unsigned(b.size()));      // without the file: silence
#else
  std::vector<int16_t> t = UnpackFlac(kList[i].place.from, unsigned(kList[i].place.to - kList[i].place.from));
#endif
  t.resize(kList[i].length);
  return t;
}

}  // namespace xxl
