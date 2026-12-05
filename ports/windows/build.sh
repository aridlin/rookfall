#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${SDL2_MINGW:?Set SDL2_MINGW to the x86_64-w64-mingw32 folder of SDL2-devel-mingw}"
mkdir -p build/windows
x86_64-w64-mingw32-windres ports/windows/icon.rc -O coff -o build/windows/icon.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -s -static-libstdc++ -static-libgcc -mwindows -Iinclude -I"$SDL2_MINGW/include" src/app.cpp build/windows/icon.o -L"$SDL2_MINGW/lib" -static -lSDL2.dll -lshell32 -o build/windows/Rookfall.exe
cp "$SDL2_MINGW/bin/SDL2.dll" build/windows/
