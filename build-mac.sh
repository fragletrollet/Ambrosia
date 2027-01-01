#!/bin/sh
# Builds everything on a Mac, for Intel and Apple silicon. Usage: ./build-mac.sh [install]
set -e
cd "$(dirname "$0")"
xcode-select -p >/dev/null 2>&1 || { echo "Run this first, then try again: xcode-select --install"; exit 1; }
command -v cmake >/dev/null || { echo "CMake is missing: brew install cmake, or cmake.org/download"; exit 1; }
tools/fetch.sh
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DEURORACK="$PWD/deps/eurorack" -DDPF_PATH="$PWD/deps/dpf"
cmake --build build/mac -j "$(sysctl -n hw.ncpu)"
# Signed with no identity: enough for the Mac to run it, not enough to skip its warning.
for f in build/mac/bin/*.vst3 build/mac/bin/*.component build/mac/bin/*.app; do [ -e "$f" ] && codesign --force --deep -s - "$f"; done
if [ "$1" = install ]; then
  p="$HOME/Library/Audio/Plug-Ins"; mkdir -p "$p/VST3" "$p/Components"
  # XXLSynth is the same plugin under its old name. Two with the same identity confuse music programs.
  rm -rf "$p/VST3/Ambrosia.vst3" "$p/Components/Ambrosia.component" "$p/VST3/XXLSynth.vst3" "$p/Components/XXLSynth.component"
  cp -R build/mac/bin/Ambrosia.vst3 "$p/VST3/"; cp -R build/mac/bin/Ambrosia.component "$p/Components/"
  echo "Installed in $p"
fi
