#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Distinguish rulesets built at different revisions, including the browser build.
revision=$(git rev-parse --short=12 HEAD 2>/dev/null || echo development)
version=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' ports/android/AndroidManifest.xml)
: "${version:?Missing Android manifest version}"
case "${1:-native}" in
 native) mkdir -p build
         python3 tools/embed-soundtrack.py build/soundtrack.S
         tools/build-audio.sh "$PWD/build/audio-native"
         audio="$PWD/build/audio-native/sdk"
         c++ -std=c++17 "-DROOK_BALANCE_BUILD=\"$revision\"" "-DROOKFALL_VERSION=\"$version\"" -O2 -s -Wl,--gc-sections -Iinclude -I"$audio/include" src/app.cpp build/soundtrack.S \
             $(pkg-config --cflags --libs sdl2 glesv2) "$audio/lib/librook_opusfile.a" \
             "$audio/lib/libopus.a" "$audio/lib/libogg.a" -lm -o rookfall ;;
 web) em++ -std=c++17 "-DROOK_BALANCE_BUILD=\"$revision\"" "-DROOKFALL_VERSION=\"$version\"" -O2 -Iinclude src/app.cpp -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=2097152 -sFILESYSTEM=0 -sENVIRONMENT=web -o public/rook-runtime.js ;;
esac
