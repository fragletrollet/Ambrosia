#!/bin/sh
# Gets the exact versions of the two code bases this project builds on. Usage: tools/fetch.sh [FOLDER]
set -e
root=$(cd "$(dirname "$0")/.." && pwd); to=${1:-$root/deps}
[ -f "$to/VERSIONS" ] && exit 0      # the source zip comes with the exact versions, already patched
get() {   # folder, address, revision
  [ -d "$to/$1/.git" ] && return
  mkdir -p "$to/$1"; cd "$to/$1"; git init -q; git remote add origin "$2"
  git fetch -q --depth 1 origin "$3"; git checkout -q FETCH_HEAD
}
get eurorack https://github.com/pichenettes/eurorack f4cfa7697095a28d292bff758beb51deb49b5a86
git -C "$to/eurorack" submodule update -q --init --depth 1 stmlib
if [ ! -d "$to/dpf/.git" ]; then
  get dpf https://github.com/DISTRHO/DPF b2db699be0a10fb06690313ac5e097bfb4fe5d66
  git -C "$to/dpf" submodule update -q --init --depth 1 --recursive
  git -C "$to/dpf" apply "$root/tools/dpf.patch"
fi
