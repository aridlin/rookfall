#!/bin/sh
set -eu
source_dir=$(CDPATH= cd -- "$(dirname "$0")/../ports/audio" && pwd)
build_dir=$1
shift
cmake -S "$source_dir" -B "$build_dir" -DCMAKE_BUILD_TYPE=MinSizeRel "$@"
cmake --build "$build_dir" --target rook_opusfile --parallel "${BUILD_JOBS:-2}"
cmake --install "$build_dir" --prefix "$build_dir/sdk" --component rook-audio
