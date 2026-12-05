#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${SDL2_MINGW:?Set SDL2_MINGW to the x86_64-w64-mingw32 folder of SDL2-devel-mingw}"
mkdir -p build/windows
python3 tools/embed-notices.py build/windows/third_party_notices.hpp build/windows/release_version.h
x86_64-w64-mingw32-windres -Ibuild/windows ports/windows/icon.rc -O coff -o build/windows/icon.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -s -mwindows -DROOK_EMBED_NOTICES \
    -Iinclude -Ibuild/windows -I"$SDL2_MINGW/include" src/app.cpp build/windows/icon.o \
    -static "$SDL2_MINGW/lib/libSDL2.a" -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 \
    -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid \
    -o build/windows/Rookfall.exe
