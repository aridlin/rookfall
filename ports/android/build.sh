#!/bin/sh
# Use the release's integrated Rookfall sources and its matching flight engine.
set -eu
cd "$(dirname "$0")/../.."
export ROOK_ROOT="$PWD"
: "${ANDROID_OUT:?Set ANDROID_OUT to a dedicated external Android build directory}"
: "${APK_KEY_ALIAS:=androiddebugkey}"
export APK_KEY_ALIAS
revision=$(cat SLIPSTREAM_REVISION)
printf '%s\n' "$revision" | grep -Eq '^[0-9a-f]{40}$' || { echo "Invalid SLIPSTREAM_REVISION" >&2; exit 1; }
: "${SLIPSTREAM_ROOT:=$PWD/../Slipstream-$revision}"
if [ ! -f "$SLIPSTREAM_ROOT/tooling/android/build.sh" ]; then
    echo "Set SLIPSTREAM_ROOT or extract https://github.com/aridlin/Slipstream/archive/$revision.tar.gz beside this release." >&2
    exit 1
fi
if [ -e "$SLIPSTREAM_ROOT/.git" ] && [ "$(git -C "$SLIPSTREAM_ROOT" rev-parse HEAD)" != "$revision" ]; then
    echo "Check out Slipstream $revision for this release." >&2
    exit 1
fi
test -f src/black_sun.hpp && grep -Fq 'bool storyFlight(' src/android.hpp || {
    echo "Missing the integrated Rookfall story sources." >&2
    exit 1
}
# The pinned engine checks the manifest against its template and takes
# the app version and build number from this Rookfall checkout.
exec bash "$SLIPSTREAM_ROOT/tooling/android/build.sh" rookfall
