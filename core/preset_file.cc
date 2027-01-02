#include "core/preset_file.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "core/presets.h"

namespace xxl {

// Own number conversion: that of the C library writes a decimal comma if the music program asked for one.
static void Number(double v, std::string* out) {
  if (v < 0) { *out += '-'; v = -v; }
  const uint64_t n = uint64_t(v * 1e9 + .5);
  *out += std::to_string(n / 1000000000);
  std::string f = std::to_string(n % 1000000000 + 1000000000).substr(1);
  while (!f.empty() && f.back() == '0') f.pop_back();
  if (!f.empty()) *out += '.' + f;
}
static bool Number(const char* s, const char* end, float* out) {
  const bool minus = s < end && *s == '-';
  double v = 0, place = 0; int digits = 0;
  for (s += minus; s < end; ++s) {
    if (*s == '.' && place == 0) place = 1;
    else if (*s >= '0' && *s <= '9' && ++digits < 30) { v = v * 10 + (*s - '0'); place *= 10; }
    else return false;
  }
  if (place > 0) v /= place;
  *out = float(minus ? -v : v);
  return digits > 0;
}

static std::string Symbol(int part, int p) { return part ? "P" + std::to_string(part + 1) + "_" + kParams[p].symbol : std::string(kParams[p].symbol); }
// Buttons that are only held for a moment are never stored as pressed.
static void Line(const std::string& symbol, int p, float v, std::string* out) { *out += symbol + ' '; Number(p == FX_SEED || p == FX2_SEED ? 0 : v, out); *out += '\n'; }

std::string WriteSound(const float* host, int part, const StationList& stations) {
  std::string s = "Ambrosia sound 1\n";
  for (int i = 0; i < kNumSound; ++i) {
    const int p = SoundParam(i);
    float v = host[HostIndex(part, p)];
    if (p == VOICE_COUNT && v < 1) v = 1;
    Line(kParams[p].symbol, p, v, &s);
  }
  if (IsRadio(host[HostIndex(part, OSC_A_RADIO)]) || IsRadio(host[HostIndex(part, OSC_B_RADIO)])) s += "#radio " + WriteStations(stations) + "\n";
  return s + "end\n";
}
// Where the steps were until 0.10, see core/pattern.h.
static bool Gone(int p) { return (p >= STEP1_ON && p <= STEP16_BRANCH) || (p >= STEP1_CV1 && p < SLOT17_SRC); }
static const char kLetters64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
std::string WriteWave(const WaveFile& w) {
  std::string s;
  const size_t size = 2 * w.raw.size();
  auto Byte = [&](size_t i) { return i < size ? uint32_t(uint16_t(w.raw[i / 2]) >> (i & 1 ? 8 : 0)) & 255 : 0; };
  for (size_t i = 0; i < size; i += 3) {
    const uint32_t v = Byte(i) << 16 | Byte(i + 1) << 8 | Byte(i + 2);
    for (int k = 0; k < 4; ++k) s += i + k > size ? '=' : kLetters64[v >> (18 - 6 * k) & 63];
  }
  return s + ' ' + w.name;
}
bool ReadWave(const std::string& text, WaveFile* w) {
  const size_t bytes = 2 * wave::kFileSamples, length = (bytes + 2) / 3 * 4;
  if (text.size() < length + 2 || text[length] != ' ') return false;
  const std::string name = CleanName(text.substr(length + 1));
  if (name.empty()) return false;
  std::vector<int16_t> raw(wave::kFileSamples);
  uint32_t v = 0; size_t at = 0;
  for (size_t i = 0; i < length; ++i) {
    const char* c = text[i] == '=' && i >= length - 2 ? kLetters64 : text[i] ? strchr(kLetters64, text[i]) : nullptr;
    if (!c) return false;
    v = v << 6 | uint32_t(c - kLetters64);
    if (i % 4 == 3) { for (int k = 2; k >= 0 && at < bytes; --k, ++at) { const uint32_t b = v >> 8 * k & 255; raw[at / 2] = int16_t(at & 1 ? uint16_t(raw[at / 2]) | b << 8 : b); } v = 0; }
  }
  w->name = name; w->raw.swap(raw);
  return true;
}
bool ReadWave(const std::string& file, const std::string& name, WaveFile* w) {
  std::vector<int16_t> raw(wave::kFileSamples);
  if (!wave::ReadFile(reinterpret_cast<const uint8_t*>(file.data()), file.size(), raw.data())) return false;
  w->name = CleanName(name); if (w->name.empty()) w->name = "WAVES";
  w->raw.swap(raw);
  return true;
}

std::string WriteSetup(const float* host, const Bank& bank, const Waves& waves, const StationList& stations) {
  std::string s = "Ambrosia setup 2\n";
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (!Gone(p)) Line(Symbol(part, p), p, host[i], &s); }
  for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k)
    if (bank.at[i][k] && !bank.at[i][k]->empty()) s += "#pattern " + std::to_string(i + 1) + " " + std::to_string(k + 1) + " " + WritePattern(*bank.at[i][k]) + "\n";
  for (int i = 0; i < WaveSet::kMax; ++i) if (waves.at[i]) s += "#waves " + std::to_string(i + 1) + " " + WriteWave(*waves.at[i]) + "\n";      // 0.13 and older skip these
  if (!stations.files.empty() || stations.set != SET_FIRST_TEN) s += "#radio " + WriteStations(stations) + "\n";
  return s + "end\n";
}

std::string WriteChanges(const float* host, const Bank& bank) {
  std::string s = "Ambrosia setup 2\n";
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (!Gone(p) && host[i] != MissingOf(part, p)) Line(Symbol(part, p), p, host[i], &s); }
  for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k)
    if (bank.at[i][k] && !bank.at[i][k]->empty()) s += "#pattern " + std::to_string(i + 1) + " " + std::to_string(k + 1) + " " + WritePattern(*bank.at[i][k]) + "\n";
  return s + "end\n";
}

// Values of unknown parameters are skipped, missing ones keep what is in v.
static bool Read(const std::string& text, const char* title, const std::vector<std::string>& symbols, const std::vector<int>& params, float* v, Bank* bank = nullptr, Waves* waves = nullptr, StationList* stations = nullptr) {
  const char* s = text.data(); const char* const stop = s + text.size();
  bool titled = false; size_t at = 0;
  while (s < stop) {
    const char* end = std::find(s, stop, '\n'); const char* next = end < stop ? end + 1 : stop;
    while (end > s && (end[-1] == '\r' || end[-1] == ' ')) --end;
    const size_t length = end - s;
    int pattern, part, skip;
    if (bank && titled && length > 9 && !memcmp(s, "#pattern ", 9)) {
      const std::string line(s + 9, length - 9);
      PartPattern p;
      if (sscanf(line.c_str(), "%d %d %n", &pattern, &part, &skip) < 2 || pattern < 1 || pattern > kNumPatterns || part < 1 || part > kNumParts || !ReadPattern(line.substr(skip), &p)) return false;
      bank->at[pattern - 1][part - 1] = std::make_shared<PartPattern>(p);
    }
    else if (waves && titled && length > 9 && !memcmp(s, "#waves ", 7)) {
      auto w = std::make_shared<WaveFile>();
      if (s[7] < '1' || s[7] >= '1' + WaveSet::kMax || s[8] != ' ' || !ReadWave(std::string(s + 9, length - 9), w.get())) return false;
      waves->at[s[7] - '1'] = w;
    }
    else if (stations && titled && length > 7 && !memcmp(s, "#radio ", 7)) *stations = ReadStations(std::string(s + 7, length - 7));
    else if (!length || *s == '#') {}
    else if (!titled) {        // "Ambrosia sound 1": a file of another main version is refused
      // Before 0.8 the first word was "XXL Synth".
      const size_t old = length > 9 && !memcmp(s, "XXL Synth", 9) ? 9 : 0, skip = old ? 8 : 0;
      if (length - old != strlen(title) - skip || memcmp(s + old, title + skip, length - old)) return false;
      titled = true;
    }
    else if (length == 3 && !memcmp(s, "end", 3)) return true;
    else {
      const char* gap = std::find(s, end, ' ');
      float x;
      if (gap == end || !Number(gap + 1, end, &x)) return false;
      for (size_t k = 0; k < symbols.size(); ++k) {          // the files keep the order, so the first try is right
        const size_t i = (at + k) % symbols.size();
        if (symbols[i].size() != size_t(gap - s) || memcmp(symbols[i].data(), s, gap - s)) continue;
        const ParamInfo& q = kParams[params[i]];
        x = std::max(q.min, std::min(q.max, x));
        v[i] = params[i] == FX_SEED || params[i] == FX2_SEED ? 0 : IsStepped(q.kind) ? roundf(x) : x;
        at = i + 1;
        break;
      }
    }
    s = next;
  }
  return false;                // no "end": only a part of the file
}

bool ReadSound(const std::string& text, int part, float* host, StationList* stations) {
  static std::vector<std::string> symbols; static std::vector<int> params;
  if (symbols.empty()) for (int i = 0; i < kNumSound; ++i) { params.push_back(SoundParam(i)); symbols.push_back(kParams[SoundParam(i)].symbol); }
  float v[kNumSound];
  for (int i = 0; i < kNumSound; ++i) v[i] = MissingOf(0, SoundParam(i));
  StationList read; read.set = SET_FIRST_30;      // what a sound had that does not say so: an earlier list
  if (!Read(text, "Ambrosia sound 1", symbols, params, v, nullptr, nullptr, &read)) return false;
  if (stations) *stations = read;
  PutSound(v, part, host);
  return true;
}
// Does this part turn MORPH of RADIO away from the middle, or go through the stations?
bool Drifts(const float* host, int part, const Bank* bank) {
  static const int kOf[2][4] = { { OSC_A_RADIO, OSC_A_HARMONICS, OSC_A_MORPH, OSC_A_MORPH_MOD }, { OSC_B_RADIO, OSC_B_HARMONICS, OSC_B_MORPH, OSC_B_MORPH_MOD } };
  const auto At = [&](int p) { return host[HostIndex(part, p)]; };
  for (const auto& o : kOf) {
    if (!IsRadio(At(o[0]))) continue;
    if (fabsf(At(o[2]) - .5f) > .05f || At(o[3]) != 0) return true;
    for (int i = 0; i < kNumSlots; ++i) { const int to = int(At(SlotParam(i) + 1)); if (At(SlotParam(i)) > .5f && to >= 0 && to < kNumDestinations) for (int k = 1; k < 4; ++k) if (kDestinations[to].param == o[k]) return true; }
    if (bank) for (const auto& row : bank->at) if (row[part]) for (int i = 0; i < row[part]->num_locks; ++i) { const PatternLock& l = row[part]->lock[i]; if (l.to == o[2] || l.to == o[3] || (l.to == o[1] && l.random > 0)) return true; }
  }
  return false;
}
// Are all stations it listens to in the list of today as they were?
bool KeepsStations(const float* host, int part, int set, const Bank* bank, int to) {
  static const int kOf[2][2] = { { OSC_A_RADIO, OSC_A_HARMONICS }, { OSC_B_RADIO, OSC_B_HARMONICS } };
  for (const auto& o : kOf) {
    if (!IsRadio(host[HostIndex(part, o[0])])) continue;
    if (!StillThere(host[HostIndex(part, o[1])], set, to)) return false;
    if (bank) for (const auto& row : bank->at) if (row[part]) for (int i = 0; i < row[part]->num_locks; ++i) { const PatternLock& l = row[part]->lock[i]; if (l.to == o[1] && l.value >= 0 && !StillThere(l.value, set, to)) return false; }
  }
  return true;
}
int StationsWith(const float* v, int part, int from, const float* all, int song, const Bank& bank, bool ends, bool* others) {
  bool kept = !ends; *others = ends;
  const auto Listens = [&](int k) { return k != part && (IsRadio(all[HostIndex(k, OSC_A_RADIO)]) || IsRadio(all[HostIndex(k, OSC_B_RADIO)])); };
  for (int k = 0; k < kNumParts; ++k) if (Listens(k)) { *others = true; kept &= KeepsStations(all, k, song, &bank) && !(song != SET_ALL && Drifts(all, k, &bank)); }
  // Nobody else listens: the sound brings the older list if that of today has not all of it as it was. Otherwise the song keeps what it hears, if the sound can be had from an older list that has both.
  if (*others ? song == SET_ALL || kept : KeepsStations(v, part, from) && !(from != SET_ALL && Drifts(v, part))) return SET_ALL;
  for (int older : { *others ? song : from, *others ? from : song, int(SET_46), int(SET_53) }) {      // first the one it was made with: there the neighbours are right too
    if (older != SET_53 && (older == SET_ALL || !IsDial(older))) continue;
    bool all_there = KeepsStations(v, part, from, nullptr, older);
    if (*others) for (int k = 0; k < kNumParts; ++k) if (Listens(k)) all_there &= KeepsStations(all, k, song, &bank, older);
    if (all_there) return older;
  }
  return SET_ALL;
}
bool ReadSetup(const std::string& text, float* host, Bank* bank, Waves* waves, StationList* stations) {
  std::vector<std::string> symbols; std::vector<int> params; std::vector<float> v;
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); params.push_back(p); symbols.push_back(Symbol(part, p)); v.push_back(MissingOf(part, p)); }
  Bank read; Waves read_waves; StationList read_stations; read_stations.set = SET_FIRST_TEN;      // what the first list left out
  const std::vector<float> fresh = v;
  if (!Read(text, "Ambrosia setup 2", symbols, params, v.data(), &read, &read_waves, &read_stations)) {        // 1: until 0.10
    v = fresh; read = Bank(); read_waves = Waves(); read_stations.set = SET_FIRST_TEN;
    if (!Read(text, "Ambrosia setup 1", symbols, params, v.data())) return false;
  }
  if (IsOld(v.data())) Convert(v.data(), &read);
  bool radio = false; for (int k = 0; k < kNumParts; ++k) for (int p : { OSC_A_RADIO, OSC_B_RADIO }) radio |= IsRadio(v[HostIndex(k, p)]);
  const bool framed = text.find("\nend\n#there ") != std::string::npos || !text.compare(0, 7, "#there ");      // the far end of FRAME listens to the same stations
  if (!radio && !framed && read_stations.files.empty()) read_stations.set = SET_ALL;      // nobody has listened to them yet
  // The older lists had other neighbours on the dial, and stations that are gone or play at another speed now: such a setup stays as it is, until somebody asks for the list of today.
  if (read_stations.Older() && !framed) {
    bool drifts = false; for (int k = 0; k < kNumParts; ++k) drifts |= Drifts(v.data(), k, &read) || !KeepsStations(v.data(), k, read_stations.set, &read);
    if (!drifts) { for (int k = 0; k < kNumParts; ++k) ToAllStations(v.data(), k, read_stations.set, &read); read_stations.set = SET_ALL; }
  }
  std::copy(v.begin(), v.end(), host); *bank = read; if (waves) *waves = read_waves; if (stations) *stations = read_stations;
  return true;
}

void ToAllStations(float* host, int part, int set, Bank* bank, int to) {
  if (set == to) return;
  const float less = float(set == SET_FIRST_TEN ? kBuiltIn : StationsOf(set)) / StationsOf(to);
  static const int kOf[2][2] = { { OSC_A_RADIO, OSC_A_HARMONICS }, { OSC_B_RADIO, OSC_B_HARMONICS } };
  for (const auto& o : kOf) {
    if (!IsRadio(host[HostIndex(part, o[0])])) continue;
    float& h = host[HostIndex(part, o[1])]; h = InAllStations(h, set, to);
    for (int i = 0; i < kNumSlots; ++i) { const int to = int(host[HostIndex(part, SlotParam(i) + 1)]); if (to >= 0 && to < kNumDestinations && kDestinations[to].param == o[1]) host[HostIndex(part, SlotParam(i) + 2)] *= less; }
    if (bank) for (auto& row : bank->at) {
      const auto& was = row[part]; bool any = false;
      if (was) for (int i = 0; i < was->num_locks; ++i) any |= was->lock[i].to == o[1];
      if (!any) continue;
      auto p = std::make_shared<PartPattern>(*was);
      for (int i = 0; i < p->num_locks; ++i) if (p->lock[i].to == o[1]) { PatternLock& l = p->lock[i]; if (l.value >= 0) l.value = InAllStations(l.value, set, to); l.random *= less; }
      row[part] = p;
    }
  }
}

static char Upper(char c) { return c >= 'a' && c <= 'z' ? char(c - 32) : c; }
bool SameName(const std::string& a, const std::string& b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return Upper(x) == Upper(y); });
}
std::string CleanName(const std::string& name) {
  std::string s;
  for (char c : name) if (c >= ' ' && c != 127 && !strchr("\\/:*?\"<>|.%", c)) s += c;    // other alphabets are dropped too
  s.erase(0, s.find_first_not_of(' '));
  s = s.substr(0, kMaxName);
  while (!s.empty() && s.back() == ' ') s.pop_back();
  static const char* const taken[] = { "CON", "PRN", "AUX", "NUL" };       // Windows does not allow these
  for (const char* t : taken) if (SameName(s, t)) s += " 1";
  if (s.size() == 4 && (SameName(s.substr(0, 3), "COM") || SameName(s.substr(0, 3), "LPT")) && s[3] >= '0' && s[3] <= '9') s.insert(3, " ");
  return s;
}
}  // namespace xxl
