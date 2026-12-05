#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${SDL2_SOURCE:?Set SDL2_SOURCE to the extracted SDL2 2.32.10 source tree}"
output="${ROOK_LINUX_BUILD_DIR:-$PWD/build/linux}"
cmake -S "$SDL2_SOURCE" -B "$output/sdl-build" \
    -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_INSTALL_PREFIX="$output/sdl" \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF \
    -DSDL_RENDER=OFF -DSDL_VULKAN=OFF -DSDL_DISKAUDIO=OFF \
    -DSDL_JOYSTICK=OFF -DSDL_HAPTIC=OFF -DSDL_HIDAPI=OFF -DSDL_SENSOR=OFF
cmake --build "$output/sdl-build" --parallel "${BUILD_JOBS:-2}"
cmake --install "$output/sdl-build"
cmake -S ports/linux -B "$output/game" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$output/sdl" -DROOK_SDL_PREFIX="$output/sdl"
cmake --build "$output/game" --parallel "${BUILD_JOBS:-2}"
