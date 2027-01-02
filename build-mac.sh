#!/bin/sh
# Builds everything on a Mac, for Intel and Apple silicon. Usage: ./build-mac.sh [install]
set -e
cd "$(dirname "$0")"
xcode-select -p >/dev/null 2>&1 || { echo "Run this first, then try again: xcode-select --install"; exit 1; }
command -v cmake >/dev/null || { echo "CMake is missing: brew install cmake, or cmake.org/download"; exit 1; }
tools/fetch.sh
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DEURORACK="$PWD/deps/eurorack" -DDPF_PATH="$PWD/deps/dpf"
cmake --build build/mac -j "$(sysctl -n hw.ncpu)"
# The program as a real app, so that no Terminal window opens beside it.
version=$(sed -n 's/^project(Ambrosia VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt); app=build/mac/bin/Ambrosia.app
rm -rf "$app.new"; mkdir -p "$app.new/Contents/MacOS"
if [ -f build/mac/bin/Ambrosia ]; then mv build/mac/bin/Ambrosia "$app.new/Contents/MacOS/"; else mv "$app/Contents/MacOS/Ambrosia" "$app.new/Contents/MacOS/"; fi
rm -rf "$app"; mv "$app.new" "$app"
cat > "$app/Contents/Info.plist" <<X
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleName</key><string>Ambrosia</string>
  <key>CFBundleExecutable</key><string>Ambrosia</string>
  <key>CFBundleIdentifier</key><string>unknowncause.ambrosia.app</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$version</string>
  <key>CFBundleVersion</key><string>$version</string>
  <key>LSMinimumSystemVersion</key><string>11.0</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.music</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSMicrophoneUsageDescription</key><string>Ambrosia only plays sound. It does not record.</string>
</dict></plist>
X
# The recordings stand once in each bundle, not once for each processor.
for f in build/mac/bin/*.vst3 build/mac/bin/*.component build/mac/bin/*.app; do [ -e "$f" ] && mkdir -p "$f/Contents/Resources" && cp build/mac/recordings.bin "$f/Contents/Resources/"; done
# Signed with no identity: enough for the Mac to run it, not enough to skip its warning.
for f in build/mac/bin/*.vst3 build/mac/bin/*.component build/mac/bin/*.app; do [ -e "$f" ] && codesign --force --deep -s - "$f"; done
if [ "$1" = install ]; then
  p="$HOME/Library/Audio/Plug-Ins"; mkdir -p "$p/VST3" "$p/Components"
  rm -rf "$p/VST3/Ambrosia.vst3" "$p/Components/Ambrosia.component"
  cp -R build/mac/bin/Ambrosia.vst3 "$p/VST3/"; cp -R build/mac/bin/Ambrosia.component "$p/Components/"
  echo "Installed in $p"
fi
