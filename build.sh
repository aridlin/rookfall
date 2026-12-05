#!/bin/sh
set -eu
cd "$(dirname "$0")"
case "${1:-native}" in
 native) mkdir -p build
         python3 tools/embed-soundtrack.py build/soundtrack.S
         c++ -std=c++17 -O2 -s -Iinclude src/app.cpp build/soundtrack.S $(pkg-config --cflags --libs sdl2 glesv2) -o rookfall ;;
 web) em++ -std=c++17 -O2 -Iinclude src/app.cpp -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 -sENVIRONMENT=web -o public/rook-runtime.js ;;
esac
