#!/bin/sh
# Run with the Emscripten SDK active after building web.
set -eu
cd "$(dirname "$0")/.."
export ROOK_WEB_BUILD="$PWD/build/room-trade"
mkdir -p "$ROOK_WEB_BUILD"
em++ -std=c++17 -O2 -Iinclude tools/room-trade-fixture.cpp -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
  -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 -sENVIRONMENT=web -o "$ROOK_WEB_BUILD/rook-runtime.js"
ROOK_TEST_TRADE=1 node tools/verify-room.cjs
ROOK_TEST_TRADE=decline node tools/verify-room.cjs
