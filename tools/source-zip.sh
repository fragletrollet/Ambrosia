#!/bin/sh
# The complete source in one file: this repository and the exact versions of the code it builds on, already patched. Usage: tools/source-zip.sh VERSION
set -e
cd "$(dirname "$0")/.."; n=Ambrosia-$1-source; t=$(mktemp -d); d=$t/get; o=$t/$n
mkdir -p "$o/deps/eurorack"; git archive HEAD | tar x -C "$o"; "$o/tools/fetch.sh" "$d"
for f in beads marbles plaits stages streams stmlib tides2; do cp -R "$d/eurorack/$f" "$o/deps/eurorack/"; done
rm -rf "$o/deps/eurorack/stmlib/third_party"; cp "$d/eurorack/README.md" "$o/deps/eurorack/"; cp -R "$d/dpf" "$o/deps/dpf"
{ echo "Mutable Instruments code: https://github.com/pichenettes/eurorack $(git -C "$d/eurorack" rev-parse HEAD)"
  echo "stmlib: https://github.com/pichenettes/stmlib $(git -C "$d/eurorack/stmlib" rev-parse HEAD)"
  echo "DPF: https://github.com/DISTRHO/DPF $(git -C "$d/dpf" rev-parse HEAD), with tools/dpf.patch already applied"
  echo "Only the folders that the plugin uses are included, without stmlib/third_party."; } > "$o/deps/VERSIONS"
find "$o/deps" -name .git -prune -exec rm -rf {} +
find "$o/deps/eurorack" -type d \( -name hardware_design -o -name bootloader \) -prune -exec rm -rf {} +
here=$PWD; rm -f "$here/$n.zip"; (cd "$t" && zip -qrX "$here/$n.zip" "$n"); rm -rf "$t"
