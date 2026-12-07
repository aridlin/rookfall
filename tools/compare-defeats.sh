#!/usr/bin/env bash
# Usage: tools/compare-defeats.sh /path/to/old-checkout media/defeat-comparison.mp4
set -euo pipefail
project=$(cd "$(dirname "$0")/.." && pwd)
before=${1:?supply the earlier Rookfall checkout}
output=${2:?supply an output MP4 path}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

record() {
    local name=$1 source=$2
    shift 2
    "${CXX:-c++}" -O2 -std=c++17 "$@" -I"$source" -I"$source/include" \
        $(pkg-config --cflags opusfile) "$project/tools/capture-defeats.cpp" \
        -lEGL -lGLESv2 -lSDL2 -lopusfile -o "$work/$name"
    mkdir "$work/$name-profile"
    XDG_DATA_HOME="$work/$name-profile" XDG_CACHE_HOME="$work" LIBGL_ALWAYS_SOFTWARE=1 \
        "$work/$name" "$work/$name.f32" | \
        ffmpeg -loglevel error -f rawvideo -pixel_format rgba -video_size 640x360 -framerate 30 -i - \
            -vf vflip -pix_fmt yuv420p -c:v libx264 -preset fast -crf 15 -threads 2 "$work/$name.mp4"
}

record before "$before"
record after "$project" -DROOK_CHECK_HAMMER_PRESENTATION
filter="hstack=inputs=2,pad=1280:424:0:32:color=0x171719"
label="drawtext=font=monospace:fontsize=16:fontcolor=white"
filter+=",$label:x=14:y=7:text='BEFORE'"
filter+=",$label:x=654:y=7:text='AFTER'"
filter+=",$label:x=14:y=399:text='Hammer into seven pieces':enable='lt(t,2.8)'"
filter+=",$label:x=14:y=399:text='Iron King and crown pickup':enable='between(t,2.8,6.999)'"
filter+=",$label:x=14:y=399:text='Hammer into seven pieces  /  reduced effects':enable='between(t,7,9.799)'"
filter+=",$label:x=14:y=399:text='Iron King and crown pickup  /  reduced effects':enable='gte(t,9.8)'"
filter+=",drawtext=font=monospace:fontsize=13:fontcolor=0xd4d4d4:x=w-tw-14:y=401:text='STAGED IN GAME   /   DEFAULT AUDIO FROM AFTER'"
XDG_CACHE_HOME="$work" ffmpeg -loglevel error -y -i "$work/before.mp4" -i "$work/after.mp4" \
    -f f32le -ar 32000 -ac 2 -i "$work/after.f32" -f f32le -ar 32000 -ac 2 -i "$work/before.f32" \
    -filter_complex "[0:v][1:v]$filter[v]" -map '[v]' -map 2:a -map 3:a \
    -metadata:s:a:0 handler_name="After" -metadata:s:a:1 handler_name="Before" \
    -disposition:a:0 default -disposition:a:1 0 -c:a aac -b:a 100k \
    -pix_fmt yuv420p -c:v libx264 -crf 18 -preset fast -threads 2 -movflags +faststart "$output"

# Pair the first lethal contact with the monarch's crown handoff.
ffmpeg -loglevel error -y -i "$output" -vf "select='eq(n,17)+eq(n,110)',tile=1x2" \
    -frames:v 1 "${output%.*}.png"
