#!/usr/bin/env bash
# From the repository root. Supplying an output directory is optional.
set -euo pipefail
out="${1:-build/spotlight}"
mkdir -p "$out"
cxx="${CXX:-clang++}"
"$cxx" -std=c++17 -O0 -I. -Isrc -Iinclude $(pkg-config --cflags opusfile) \
 tools/spotlight/geometry.cpp -lEGL -lGLESv2 -lSDL2 -lopusfile -pthread -o "$out/geometry"
"$cxx" -std=c++17 -O3 tools/spotlight/poster.cpp -lpng -o "$out/poster"
(cd "$out" && ./geometry | ./poster)
node tools/spotlight/export.cjs "$out"
