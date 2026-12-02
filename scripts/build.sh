#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
target=${1:-native}
mkdir -p "build/$target"
export ZIG_GLOBAL_CACHE_DIR="${ZIG_GLOBAL_CACHE_DIR:-$PWD/build/zig-cache}"
common=(-O2 -Wall -Wextra -Werror -fPIC -fvisibility=hidden -Isrc)
if [[ $target == native ]]; then
  cc=(gcc); cxx=(g++)
elif [[ $target == aarch64 ]]; then
  # Pin the oldest runtime needed by this plugin; Melodee's ARM64 Linux supplies newer glibc.
  zig_python=${ZIG_PYTHON:-.venv/bin/python}
  cc=("$zig_python" -m ziglang cc -target aarch64-linux-gnu.2.31)
  cxx=("$zig_python" -m ziglang c++ -target aarch64-linux-gnu.2.31)
else echo "Usage: $0 [native|aarch64]" >&2; exit 2; fi
"${cc[@]}" "${common[@]}" -std=c11 -c src/engine.c -o "build/$target/engine.o"
"${cc[@]}" "${common[@]}" -std=c11 -c src/platform.c -o "build/$target/platform.o"
"${cxx[@]}" "${common[@]}" -std=c++17 -Ivendor/sample-sdk -shared src/plugin.cpp "build/$target/engine.o" "build/$target/platform.o" -lm -Wl,--version-script=src/exports.map -o "build/$target/VerbalSample.so"

"${cc[@]}" "${common[@]}" -DVOICESYNTH_PLAYER=1 -Wno-unused-function -std=c11 -c src/engine.c -o "build/$target/instrument-engine.o"
"${cxx[@]}" "${common[@]}" -DVERBAL_INSTRUMENT=1 -std=c++17 -Ivendor/sample-sdk -shared src/plugin.cpp "build/$target/instrument-engine.o" "build/$target/platform.o" -lm -Wl,--version-script=src/exports.map -o "build/$target/VerbalInstrument.so"
