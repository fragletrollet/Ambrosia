#!/bin/sh
# Builds the Windows files on Linux. Needs cmake, ninja and g++-mingw-w64-x86-64-posix.
set -e
cd "$(dirname "$0")"
tools/fetch.sh
cmake -G Ninja -S . -B build/win -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/mingw.cmake" -DEURORACK="$PWD/deps/eurorack" -DDPF_PATH="$PWD/deps/dpf"
cmake --build build/win
x86_64-w64-mingw32-strip build/win/bin/Ambrosia.exe build/win/bin/Ambrosia.vst3/Contents/x86_64-win/Ambrosia.vst3
