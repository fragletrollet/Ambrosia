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
static void Line(const std::string& symbol, int p, float v, std::string* out) { *out += symbol + ' '; Number(p == FX_SEED ? 0 : v, out); *out += '\n'; }

std::string WriteSound(const float* host, int part) {
  std::string s = "Ambrosia sound 1\n";
  for (int i = 0; i < kNumSound; ++i) {
    const int p = SoundParam(i);
    float v = host[HostIndex(part, p)];
    if (p == VOICE_COUNT && v < 1) v = 1;
    Line(kParams[p].symbol, p, v, &s);
  }
  return s + "end\n";
}
// Where the steps were until 0.10, see core/pattern.h.
static bool Gone(int p) { return (p >= STEP1_ON && p <= STEP16_BRANCH) || (p >= STEP1_CV1 && p < SLOT17_SRC); }
std::string WriteSetup(const float* host, const Bank& bank) {
  std::string s = "Ambrosia setup 2\n";
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (!Gone(p)) Line(Symbol(part, p), p, host[i], &s); }
  for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k)
    if (bank.at[i][k] && !bank.at[i][k]->empty()) s += "#pattern " + std::to_string(i + 1) + " " + std::to_string(k + 1) + " " + WritePattern(*bank.at[i][k]) + "\n";
  return s + "end\n";
}

// Values of unknown parameters are skipped, missing ones keep what is in v.
static bool Read(const std::string& text, const char* title, const std::vector<std::string>& symbols, const std::vector<int>& params, float* v, Bank* bank = nullptr) {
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
        v[i] = params[i] == FX_SEED ? 0 : IsStepped(q.kind) ? roundf(x) : x;
        at = i + 1;
        break;
      }
    }
    s = next;
  }
  return false;                // no "end": only a part of the file
}

bool ReadSound(const std::string& text, int part, float* host) {
  static std::vector<std::string> symbols; static std::vector<int> params;
  if (symbols.empty()) for (int i = 0; i < kNumSound; ++i) { params.push_back(SoundParam(i)); symbols.push_back(kParams[SoundParam(i)].symbol); }
  float v[kNumSound];
  for (int i = 0; i < kNumSound; ++i) v[i] = kParams[SoundParam(i)].def;
  if (!Read(text, "Ambrosia sound 1", symbols, params, v)) return false;
  PutSound(v, part, host);
  return true;
}
bool ReadSetup(const std::string& text, float* host, Bank* bank) {
  std::vector<std::string> symbols; std::vector<int> params; std::vector<float> v;
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); params.push_back(p); symbols.push_back(Symbol(part, p)); v.push_back(DefaultOf(part, p)); }
  Bank read;
  const std::vector<float> fresh = v;
  if (!Read(text, "Ambrosia setup 2", symbols, params, v.data(), &read)) {        // 1: until 0.10
    v = fresh; read = Bank();
    if (!Read(text, "Ambrosia setup 1", symbols, params, v.data())) return false;
  }
  if (IsOld(v.data())) Convert(v.data(), &read);
  std::copy(v.begin(), v.end(), host); *bank = read;
  return true;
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
