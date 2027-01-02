#include "plugin/stations.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "plugin/library.h"

namespace fs = std::filesystem;
using namespace xxl;

namespace stations {

static fs::path Root() { const std::string f = library::Folder(); return f.empty() ? fs::path() : fs::u8path(f) / "Radio"; }
static fs::path Where(const std::string& folder) { return folder.empty() ? Root() : Root() / fs::u8path(folder); }
static std::string Lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static bool Before(const std::string& a, const std::string& b) { const std::string x = Lower(a), y = Lower(b); return x != y ? x < y : a < b; }

struct Sound { int kind, channels, bits; double rate; uint64_t at, frames; };      // kind 1: whole numbers, 3: floating point
static uint32_t Number(const unsigned char* p, int n) { uint32_t v = 0; for (int i = n; i--;) v = v << 8 | p[i]; return v; }
static bool Look(std::ifstream& f, const std::string& name, Sound* s) {
  f.seekg(0, std::ios::end);
  const std::streamoff all = f.tellg();
  if (!f || all <= 0) return false;
  const uint64_t size = uint64_t(all);
  const std::string end = name.size() > 4 ? Lower(name.substr(name.size() - 4)) : "";
  if (end == ".raw") { *s = { 1, 1, 16, 44100, 0, size / 2 }; return s->frames > 0; }
  if (end != ".wav") return false;
  unsigned char h[40];
  f.seekg(0);
  if (!f.read(reinterpret_cast<char*>(h), 12) || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return false;
  bool known = false;
  for (uint64_t at = 12; at + 8 <= size;) {
    f.seekg(std::streamoff(at));
    if (!f.read(reinterpret_cast<char*>(h), 8)) return false;
    const uint64_t length = Number(h + 4, 4), body = at + 8;
    if (!memcmp(h, "fmt ", 4)) {
      const int n = int(std::min<uint64_t>(length, 40));
      if (n < 16 || !f.read(reinterpret_cast<char*>(h), n)) return false;
      s->kind = int(Number(h, 2)); s->channels = int(Number(h + 2, 2)); s->rate = Number(h + 4, 4); s->bits = int(Number(h + 14, 2));
      if (s->kind == 0xfffe && n >= 26) s->kind = int(Number(h + 24, 2));
      known = s->channels > 0 && s->channels <= 64 && s->rate >= 1000 && s->rate <= 768000 &&
          (s->kind == 1 ? s->bits == 8 || s->bits == 16 || s->bits == 24 || s->bits == 32 : s->kind == 3 && (s->bits == 32 || s->bits == 64));
    } else if (!memcmp(h, "data", 4)) {
      if (!known) return false;
      s->at = body; s->frames = std::min(length, size - body) / (s->channels * s->bits / 8);      // some programs write a wrong length
      return s->frames > 0;
    }
    at = body + length + (length & 1);
  }
  return false;
}
static bool Open(const StationList& l, const std::string& file, std::ifstream* f, Sound* s) {
  f->open(Where(l.folder) / fs::u8path(file), std::ios::binary);
  return f->is_open() && Look(*f, file, s);
}

static std::vector<std::string> Files(const std::string& folder) {
  std::vector<std::string> names;
  std::error_code e;
  if (Root().empty()) return names;
  for (fs::directory_iterator i(Where(folder), e), end; !e && i != end && names.size() < 2000; i.increment(e)) {
    const std::string n = i->path().filename().u8string(), x = n.size() > 4 ? Lower(n.substr(n.size() - 4)) : "";
    std::error_code g;
    if (n[0] != '.' && (x == ".wav" || x == ".raw") && n.find('\t') == std::string::npos && !fs::is_directory(i->path(), g)) names.push_back(n);
  }
  std::sort(names.begin(), names.end(), Before);
  return names;
}
std::vector<std::string> Folders() {
  std::vector<std::string> names;
  std::error_code e;
  if (Root().empty()) return names;
  for (fs::directory_iterator i(Root(), e), end; !e && i != end && names.size() < 200; i.increment(e)) {
    const std::string n = i->path().filename().u8string();
    std::error_code g;
    if (n[0] != '.' && n.find('\t') == std::string::npos && fs::is_directory(i->path(), g) && !Files(n).empty()) names.push_back(n);
  }
  std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {      // the folders of a Radio Music card are 0 to 15
    const bool x = a.find_first_not_of("0123456789") == std::string::npos && a.size() < 9, y = b.find_first_not_of("0123456789") == std::string::npos && b.size() < 9;
    return x && y && atoi(a.c_str()) != atoi(b.c_str()) ? atoi(a.c_str()) < atoi(b.c_str()) : Before(a, b); });
  if (!Files("").empty()) names.insert(names.begin(), "");
  return names;
}
StationList Fill(const std::string& folder) {
  StationList l; l.folder = folder;
  for (const std::string& n : Files(folder)) {
    std::ifstream f; Sound s;
    if (l.files.size() < StationSet::kFiles && Open(l, n, &f, &s)) l.files.push_back(n);
  }
  return l;
}

// The longest ones are cut, all to the same length, until everything fits.
static bool Share(std::vector<int64_t>* n) {
  std::vector<int64_t> sorted = *n; std::sort(sorted.begin(), sorted.end());
  int64_t left = kStationSamples, most = -1;
  for (size_t i = 0; i < sorted.size(); ++i) { const int64_t each = left / int64_t(sorted.size() - i); if (sorted[i] > each) { most = each; break; } left -= sorted[i]; }
  if (most < 0) return false;
  for (int64_t& x : *n) x = std::min(x, most);
  return true;
}
static std::vector<int64_t> Lengths(const StationList& l, bool* cut) {
  std::vector<int64_t> n;
  for (const std::string& file : l.files) { std::ifstream f; Sound s; n.push_back(Open(l, file, &f, &s) ? std::max<int64_t>(1, int64_t(std::min(1e12, ceil(s.frames * 48000.0 / s.rate)))) : 0); }
  *cut = Share(&n);
  return n;
}
Sizes Measure(const StationList& l) {
  Sizes s = { {}, false, 0 };
  if (l.files.empty()) { for (int i = 0; i < l.Count(); ++i) s.length.push_back(BuiltInLength(i, l.set)); return s; }
  for (int64_t n : Lengths(l, &s.cut)) { s.length.push_back(int(n)); s.missing += !n; }
  return s;
}

static float Value(const unsigned char* p, const Sound& s) {
  if (s.kind == 3) { if (s.bits == 32) { float v; memcpy(&v, p, 4); return std::isfinite(v) ? v : 0; } double v; memcpy(&v, p, 8); return std::isfinite(v) ? float(v) : 0; }
  if (s.bits == 8) return (int(*p) - 128) / 128.0f;
  const int bytes = s.bits / 8;
  return float(int32_t(Number(p, bytes) << (32 - s.bits))) * (1 / 2147483648.0f);
}
std::shared_ptr<Loaded> Load(const StationList& l, const std::atomic<bool>* stop) {
  auto all = std::make_shared<Loaded>();
  if (l.files.empty()) { all->set = BuiltInStations(l.set); return all; }
  bool cut;
  const std::vector<int64_t> lengths = Lengths(l, &cut);
  all->set.count = int(std::min<size_t>(l.files.size(), StationSet::kMax));
  all->data.resize(all->set.count); all->smaller.resize(all->set.count);
  for (int i = 0; i < all->set.count; ++i) {
    if (stop && *stop) return nullptr;
    std::ifstream f; Sound s;
    all->set.at[i] = { nullptr, 0, {} };
    if (!lengths[i] || !Open(l, l.files[i], &f, &s)) continue;
    const size_t frame = s.channels * s.bits / 8;
    const uint64_t frames = std::min<uint64_t>(s.frames, uint64_t(ceil(lengths[i] * s.rate / 48000)) + 64);
    std::vector<float> one; one.reserve(frames);
    std::vector<unsigned char> part(frame * 16384);
    f.clear(); f.seekg(std::streamoff(s.at));
    while (one.size() < frames) {
      if (stop && *stop) return nullptr;
      f.read(reinterpret_cast<char*>(part.data()), std::streamsize(frame * std::min<uint64_t>(16384, frames - one.size())));
      const size_t got = size_t(f.gcount()) / frame;
      if (!got) break;
      for (size_t k = 0; k < got; ++k) { float sum = 0; for (int c = 0; c < s.channels; ++c) sum += Value(&part[k * frame + c * (s.bits / 8)], s); one.push_back(sum / s.channels); }
    }
    std::vector<int16_t>& to = all->data[i];
    to.resize(size_t(lengths[i]));
    to.resize(To48k(one.data(), int(one.size()), s.rate, to.data(), int(to.size())));
    to.shrink_to_fit();
    all->set.at[i] = { to.data(), int(to.size()), {} };
    all->smaller[i] = Smaller(to.data(), int(to.size()), true); Point(&all->set.at[i], all->smaller[i]);
  }
  return all;
}

}  // namespace stations
