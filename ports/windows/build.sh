#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/windows
if [ -z "${SDL2_MINGW:-}" ]; then
    : "${SDL2_SOURCE:?Set SDL2_SOURCE to the extracted SDL2 source or set SDL2_MINGW to the prebuilt MinGW tree}"
    SDL2_MINGW="$PWD/build/windows/sdl"
    cmake -S "$SDL2_SOURCE" -B build/windows/sdl-build \
        -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_INSTALL_PREFIX="$SDL2_MINGW" \
        -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
        -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
        -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF \
        -DSDL_RENDER=OFF -DSDL_RENDER_D3D=OFF -DSDL_VULKAN=OFF -DSDL_DISKAUDIO=OFF \
        -DSDL_JOYSTICK=OFF -DSDL_HAPTIC=OFF -DSDL_HIDAPI=OFF -DSDL_SENSOR=OFF
    cmake --build build/windows/sdl-build --parallel "${BUILD_JOBS:-2}"
    cmake --install build/windows/sdl-build
fi
tools/build-audio.sh "$PWD/build/windows/audio" -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++
audio="$PWD/build/windows/audio/sdk"
python3 tools/embed-notices.py build/windows/third_party_notices.hpp build/windows/release_version.h
python3 tools/embed-soundtrack.py build/windows/soundtrack.S
x86_64-w64-mingw32-windres -Ibuild/windows ports/windows/icon.rc -O coff -o build/windows/icon.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -s -Wl,--gc-sections -mwindows -DROOK_EMBED_NOTICES \
    -Iinclude -Ibuild/windows -I"$SDL2_MINGW/include" -I"$audio/include" src/app.cpp build/windows/icon.o build/windows/soundtrack.S \
    -static "$SDL2_MINGW/lib/libSDL2.a" "$audio/lib/librook_opusfile.a" "$audio/lib/libopus.a" "$audio/lib/libogg.a" -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 \
    -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lcomdlg32 -lsetupapi -lversion -luuid -lwinhttp -lbcrypt \
    -o build/windows/Rookfall.exe
