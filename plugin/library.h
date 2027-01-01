// The user's own presets: files in one folder, used by the program and by the plugin in every music program.
#pragma once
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
