// The user's own presets: files in one folder, used by the program and by the plugin in every music program.
#pragma once
#include <set>
#include <string>
#include <vector>

namespace library {
enum Kind { SOUND, SETUP };
std::string Folder();                                       // for reading by people
std::string Adopt(const std::string& from, const std::string& to);      // the folder to use: to, with a copy of from if it was not there
void Bring(const std::string& from, const std::string& to);             // the presets of the test version, once
void OpenFolder();                                          // in Explorer or Finder
std::vector<std::string> List(Kind kind);                   // names, in alphabetical order
bool Read(Kind kind, const std::string& name, std::string* text);
// Replaces a preset of the same name; what it replaces is kept beside it as NAME.old.
bool Write(Kind kind, const std::string& name, const std::string& text);
bool Rename(Kind kind, const std::string& from, const std::string& to);      // not onto another preset
bool Delete(Kind kind, const std::string& name);            // into the folder Deleted, where nothing is replaced
// What has a star in the browser, a line each.
std::set<std::string> Favourites();
bool KeepFavourites(const std::set<std::string>& all);
// The user's wavetable banks: WAV files of 64 x 256 samples in the folder Waves. The names as files have them, with their ending.
std::vector<std::string> ListWaves();
bool ReadWaves(const std::string& file, std::string* bytes);
// How the program without a host was left.
bool ReadSession(std::string* text);
bool WriteSession(const std::string& text);
// The width the window had last, as a part of the screen's width. 0: not known.
double WindowSize();
void KeepWindowSize(double size);
// The help mode: ? HELP in the corner of the panel.
bool HelpOn();
void KeepHelp(bool on);
}
