#include "plugin/library.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#else
#include <pwd.h>
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <CoreServices/CoreServices.h>
#endif

namespace fs = std::filesystem;

namespace library {

// Until 0.8 the synth was called XXL Synth. Its presets are copied once, and the old folder stays as it is.
// A whole copy under another name first: two programs at the same time, or a full disk, never leave half of it.
std::string Adopt(const std::string& from, const std::string& to) {
  const fs::path before = fs::u8path(from), now = fs::u8path(to);
  std::error_code e;
  if (fs::exists(now, e) || !fs::is_directory(before, e)) return to;
  fs::path copy = now; copy += ".copy" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
  fs::create_directories(now.parent_path(), e);
  fs::copy(before, copy, fs::copy_options::recursive, e);
  if (!e) fs::rename(copy, now, e);
  if (!e) return to;
  std::error_code x;
  fs::remove_all(copy, x);                       // only our own copy
  return fs::exists(now, x) ? to : from;         // not copied: go on in the old folder, and try again next time
}

// Presets made in the test version, which had a folder of its own, come along once. What has the same name but is not the
// same gets another name, and nothing is replaced.
void Bring(const std::string& from, const std::string& to) {
  const fs::path test = fs::u8path(from), now = fs::u8path(to);
  std::error_code e;
  if (to.empty() || !fs::is_directory(test, e) || fs::exists(now / "From the test version.txt", e)) return;
  auto Text = [](const fs::path& p) { std::ifstream f(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()); };
  bool all = true;
  auto Copy = [&](const fs::path& file, const fs::path& folder, const std::string& name) {
    std::error_code x;
    fs::create_directories(folder, x);
    for (const char* more : { "", " (test)", " (test 2)" }) {
      const fs::path put = folder / fs::u8path(name + more + file.extension().u8string());
      if (fs::exists(put, x)) { if (Text(put) == Text(file)) return; continue; }
      fs::copy_file(file, put, x);
      if (x) all = false;
      return;
    }
  };
  for (const char* kind : { "Sounds", "Setups" })
    for (fs::directory_iterator i(test / kind, e), end; !e && i != end; i.increment(e)) {
      const std::string ending = i->path().extension().u8string();
      if (ending == ".ambsound" || ending == ".ambsetup" || ending == ".xxlsound" || ending == ".xxlsetup") Copy(i->path(), now / kind, i->path().stem().u8string());
    }
  e.clear();
  if (fs::exists(test / "Last session.ambsetup", e)) Copy(test / "Last session.ambsetup", now / "Setups", "Ambrosia Test session");
  if (all) { std::ofstream f(now / "From the test version.txt"); f << "The presets of Ambrosia Test have been copied here.\n"; }
}

static fs::path Find() {
#if defined(_WIN32)
  if (const wchar_t* test = _wgetenv(L"XXL_PRESETS")) return test;
  wchar_t documents[MAX_PATH];
  if (SHGetFolderPathW(NULL, CSIDL_PERSONAL, NULL, 0, documents) != S_OK) return fs::path();
  const fs::path folder = documents, before = folder;
#else
  if (const char* test = getenv("XXL_PRESETS")) return test;
  const passwd* user = getpwuid(getuid());       // not HOME: inside some music programs that is another folder
  const char* home = user && user->pw_dir ? user->pw_dir : getenv("HOME");
  if (!home) return fs::path();
#if defined(__APPLE__)
  const fs::path presets = fs::path(home) / "Library/Audio/Presets", folder = presets / "Unknown Cause", before = presets / "XXL DIY";
  // 0.8 and 0.9 had them in XXL DIY/Ambrosia.
  std::error_code e;
  if (fs::is_directory(before / "Ambrosia", e)) return fs::u8path(Adopt((before / "Ambrosia").u8string(), (folder / "Ambrosia").u8string()));
#else
  const fs::path folder = fs::path(home) / ".local/share", before = folder;
#endif
#endif
  return fs::u8path(Adopt((before / "XXL Synth").u8string(), (folder / "Ambrosia").u8string()));
}
static fs::path FindAll() {
  const fs::path root = Find();
  if (root.filename() == "Ambrosia") Bring((root.parent_path() / "Ambrosia Test").u8string(), root.u8string());
  return root;
}
static const fs::path& Root() { static const fs::path root = FindAll(); return root; }
static fs::path FolderOf(Kind k) { return Root() / (k == SOUND ? "Sounds" : "Setups"); }
static const char* Ending(Kind k) { return k == SOUND ? ".ambsound" : ".ambsetup"; }
static const char* OldEnding(Kind k) { return k == SOUND ? ".xxlsound" : ".xxlsetup"; }      // until 0.9, still read
static fs::path File(Kind k, const std::string& name) { return FolderOf(k) / fs::u8path(name + Ending(k)); }

std::string Folder() { return Root().u8string(); }

void OpenFolder() {
  std::error_code e;
  if (Root().empty()) return;
  fs::create_directories(FolderOf(SOUND), e); fs::create_directories(FolderOf(SETUP), e); fs::create_directories(Root() / "Waves", e); fs::create_directories(Root() / "Radio", e);
#if defined(_WIN32)
  ShellExecuteW(NULL, L"open", Root().c_str(), NULL, NULL, SW_SHOWNORMAL);
#elif defined(__APPLE__)
  const std::string path = Root().string();
  if (CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, reinterpret_cast<const UInt8*>(path.data()), CFIndex(path.size()), true)) {
    LSOpenCFURLRef(url, NULL); CFRelease(url);
  }
#endif
}

static std::string Lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static void Sort(std::vector<std::string>* names) {
  std::sort(names->begin(), names->end(), [&](const std::string& a, const std::string& b) { const std::string x = Lower(a), y = Lower(b); return x != y ? x < y : a < b; });
}
std::vector<std::string> ListWaves() {
  std::vector<std::string> names;
  std::error_code e;
  if (Root().empty()) return names;
  for (fs::directory_iterator i(Root() / "Waves", e), end; !e && i != end && names.size() < 2000; i.increment(e)) {
    const std::string n = i->path().filename().u8string();
    if (n.size() > 4 && n[0] != '.' && Lower(n.substr(n.size() - 4)) == ".wav") names.push_back(n);
  }
  Sort(&names);
  return names;
}

std::vector<std::string> List(Kind k) {
  std::vector<std::string> names;
  std::error_code e;
  if (Root().empty()) return names;
  for (fs::directory_iterator i(FolderOf(k), e), end; !e && i != end && names.size() < 2000; i.increment(e)) {
    const std::string n = i->path().filename().u8string();
    for (const std::string ending : { Ending(k), OldEnding(k) })
      if (n.size() > ending.size() && n[0] != '.' && !n.compare(n.size() - ending.size(), ending.size(), ending)) names.push_back(n.substr(0, n.size() - ending.size()));
  }
  Sort(&names);
  names.erase(std::unique(names.begin(), names.end()), names.end());       // replaced by a newer one
  return names;
}

static bool Get(const fs::path& path, std::string* text) {
  std::error_code e;
  const auto size = fs::file_size(path, e);
  if (e || size > 4000000) return false;
  std::ifstream f(path, std::ios::binary);
  text->assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  return !f.bad() && !text->empty();
}
// First a whole new file, then the change of names: a full disk or a crash never leaves half a preset.
static bool Put(const fs::path& path, const std::string& text, bool keep) {
  std::error_code e;
  if (Root().empty()) return false;
  fs::create_directories(path.parent_path(), e);
  fs::path fresh = path; fresh += ".new";
  { std::ofstream f(fresh, std::ios::binary | std::ios::trunc); f << text; f.close(); if (!f) { fs::remove(fresh, e); return false; } }
  if (keep && fs::exists(path, e)) { fs::path old = path; old += ".old"; fs::copy_file(path, old, fs::copy_options::overwrite_existing, e); }
  fs::rename(fresh, path, e);
  if (e) { std::error_code x; fs::remove(fresh, x); return false; }
  return true;
}

bool Read(Kind k, const std::string& name, std::string* text) { return Get(File(k, name), text) || Get(FolderOf(k) / fs::u8path(name + OldEnding(k)), text); }
bool ReadWaves(const std::string& file, std::string* bytes) { return Get(Root() / "Waves" / fs::u8path(file), bytes); }
bool Write(Kind k, const std::string& name, const std::string& text) { return Put(File(k, name), text, true); }
static fs::path Existing(Kind k, const std::string& name) { std::error_code e; const fs::path p = File(k, name); return fs::exists(p, e) ? p : FolderOf(k) / fs::u8path(name + OldEnding(k)); }
bool Rename(Kind k, const std::string& from, const std::string& to) {
  std::error_code e;
  if (Root().empty() || to.empty()) return false;
  const fs::path was = Existing(k, from); fs::path now = FolderOf(k) / fs::u8path(to); now += was.extension();
  for (const fs::path& p : { File(k, to), FolderOf(k) / fs::u8path(to + OldEnding(k)) }) if (fs::exists(p, e) && !fs::equivalent(p, was, e)) return false;      // the same file: only capitals change
  fs::rename(was, now, e);
  return !e;
}
bool Delete(Kind k, const std::string& name) {
  std::error_code e;
  if (Root().empty()) return false;
  const fs::path was = Existing(k, name), folder = Root() / "Deleted" / (k == SOUND ? "Sounds" : "Setups");
  fs::create_directories(folder, e);
  for (int i = 1; i < 10000; ++i) {
    fs::path to = folder / fs::u8path(i == 1 ? name : name + " (" + std::to_string(i) + ")"); to += was.extension();
    if (fs::exists(to, e)) continue;
    fs::rename(was, to, e);
    return !e;
  }
  return false;
}
std::set<std::string> Favourites() {
  std::set<std::string> all; std::string t;
  if (!Root().empty() && Get(Root() / "Favourites.txt", &t)) for (size_t at = 0; at < t.size();) { const size_t end = std::min(t.find('\n', at), t.size()); if (end > at) all.insert(t.substr(at, end - at)); at = end + 1; }
  return all;
}
bool KeepFavourites(const std::set<std::string>& all) { std::string t; for (const std::string& s : all) t += s + "\n"; return Put(Root() / "Favourites.txt", t, false); }
bool ReadSession(std::string* text) { return !Root().empty() && (Get(Root() / "Last session.ambsetup", text) || Get(Root() / "Last session.xxlsetup", text)); }
bool WriteSession(const std::string& text) { return Put(Root() / "Last session.ambsetup", text, false); }
double WindowSize() { std::string t; return !Root().empty() && Get(Root() / "Window.txt", &t) ? std::min(1.0, std::max(0.0, atof(t.c_str()))) : 0; }
bool HelpOn() { std::string t; return Root().empty() || !Get(Root() / "Help.txt", &t) || t[0] == '1'; }      // on until somebody turns it off
void KeepHelp(bool on) { Put(Root() / "Help.txt", on ? "1" : "0", false); }
void KeepWindowSize(double size) { Put(Root() / "Window.txt", std::to_string(size), false); }

}  // namespace library
