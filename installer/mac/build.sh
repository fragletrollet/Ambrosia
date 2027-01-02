#!/bin/sh
# Makes the double-click installer. Usage: build.sh FOLDER VERSION OUTPUT.pkg
# FOLDER holds Ambrosia.vst3, Ambrosia.component and Ambrosia.app, as in the zip.
set -e
here=$(cd "$(dirname "$0")" && pwd); from=$(cd "$1" && pwd); version=$2; out=$3
work=$(mktemp -d); mkdir -p "$work/vst3" "$work/au" "$work/app" "$work/pkg" "$work/text"
ditto "$from/Ambrosia.vst3" "$work/vst3/Ambrosia.vst3"
ditto "$from/Ambrosia.component" "$work/au/Ambrosia.component"
app="$work/app/Ambrosia.app"
ditto "$from/Ambrosia.app" "$app"
xattr -cr "$work/vst3" "$work/au" "$work/app"
for f in "$work/vst3/Ambrosia.vst3" "$work/au/Ambrosia.component" "$app"; do codesign --verify --deep --strict "$f"; done
# macOS keeps a list of the Audio Units. This makes it look again, otherwise the new one only shows up after a restart.
mkdir -p "$work/scripts-au"
printf '#!/bin/sh\ntouch "$2" "$2/Ambrosia.component"\nkillall -9 AudioComponentRegistrar\nexit 0\n' > "$work/scripts-au/postinstall"
chmod +x "$work/scripts-au/postinstall"
part() {   # name, folder in the home folder
  pkgbuild --analyze --root "$work/$1" "$work/$1.plist" > /dev/null
  # Without this the installer would rather replace a copy it finds somewhere else on the disk.
  plutil -replace 0.BundleIsRelocatable -bool NO "$work/$1.plist"
  plutil -replace 0.BundleIsVersionChecked -bool NO "$work/$1.plist"
  scripts=; [ -d "$work/scripts-$1" ] && scripts="--scripts $work/scripts-$1"
  pkgbuild --root "$work/$1" $scripts --component-plist "$work/$1.plist" --identifier "unknowncause.ambrosia.$1" --version "$version" --install-location "$2" "$work/pkg/$1.pkg"
}
part vst3 /Library/Audio/Plug-Ins/VST3
part au /Library/Audio/Plug-Ins/Components
part app /Applications
for f in distribution.xml welcome.html conclusion.html; do sed "s/@VERSION@/$version/g" "$here/$f" > "$work/text/$f"; done
# The licences must come along with the files. One page to read, without an Agree button.
{ echo "Ambrosia is free software under the GNU General Public License, version 3 or later."
  echo "Source code: https://github.com/fragletrollet/Ambrosia"
  for f in "$from/LOGO.md" "$from"/licenses/*.txt "$from/LICENSE"; do
    case "$f" in *MinGW*) continue;; esac
    printf '\n\n======== %s ========\n\n' "$(basename "$f")"; cat "$f"
  done; } > "$work/text/licences.txt"
productbuild --distribution "$work/text/distribution.xml" --resources "$work/text" --package-path "$work/pkg" "$out"
rm -rf "$work"
