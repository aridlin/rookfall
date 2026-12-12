#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${ANDROID_HOME:?Android SDK required}" "${ANDROID_NDK_HOME:?Android NDK required}"
: "${APK_KEYSTORE:?Provide an Android development keystore}" "${APK_KEY_ALIAS:=androiddebugkey}"
: "${APK_STORE_PASS:?Set the keystore password}"
export APK_STORE_PASS
# Distinguish rulesets built at different revisions, including the browser build.
revision=$(git rev-parse --short=12 HEAD 2>/dev/null || echo development)
version=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' ports/android/AndroidManifest.xml)
: "${version:?Missing Android manifest version}"
out="$PWD/build/android"
mkdir -p "$out/lib" "$out/assets"
ndk="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin"
glue="$ANDROID_NDK_HOME/sources/android/native_app_glue"
for abi in arm64-v8a x86_64;do
 case "$abi" in arm64-v8a) triplet=aarch64-linux-android;;x86_64) triplet=x86_64-linux-android;;esac
 mkdir -p "$out/lib/$abi"
 tools/build-audio.sh "$out/audio-$abi" -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-26
 audio="$out/audio-$abi/sdk"
 "$ndk/${triplet}26-clang" -O2 -fPIC -I"$glue" -c "$glue/android_native_app_glue.c" -o "$out/glue-$abi.o"
 "$ndk/${triplet}26-clang++" -std=c++17 "-DROOK_BALANCE_BUILD=\"$revision\"" "-DROOKFALL_VERSION=\"$version\"" -O2 -shared -static-libstdc++ -fPIC -Wl,--gc-sections,-z,max-page-size=16384 -Wl,-soname,librookfall.so -Iinclude -I"$glue" -I"$audio/include" src/app.cpp "$out/glue-$abi.o" "$audio/lib/librook_opusfile.a" "$audio/lib/libopus.a" "$audio/lib/libogg.a" -lm -landroid -llog -lEGL -lGLESv3 -laaudio -o "$out/lib/$abi/librookfall.so"
 "$ndk/llvm-strip" --strip-unneeded "$out/lib/$abi/librookfall.so"
done
tool="$ANDROID_HOME/build-tools/35.0.0"
sdkjar="$ANDROID_HOME/platforms/android-35/android.jar"
mkdir -p "$out/java" "$out/dex"
javac --release 8 -classpath "$sdkjar" -d "$out/java" ports/android/java/*.java
"$tool/d8" --min-api 26 --lib "$sdkjar" --output "$out/dex" "$out/java/pl/aridlin/rookfall/"*.class
cp "$out/dex/classes.dex" "$out/classes.dex"
"$tool/aapt2" compile --dir ports/android/res -o "$out/res.zip"
rm -f "$out/assets"/music-*.mp3
cp FONT-LICENSE.txt public/CREDITS.txt third_party/*-LICENSE.txt public/music-*.ogg "$out/assets/"
"$tool/aapt2" link -I "$ANDROID_HOME/platforms/android-35/android.jar" --manifest ports/android/AndroidManifest.xml -0 ogg -A "$out/assets" -o "$out/base.apk" "$out/res.zip"
(cd "$out" && zip -q base.apk classes.dex lib/*/librookfall.so)
"$tool/zipalign" -f -p 4 "$out/base.apk" "$out/aligned.apk"
"$tool/apksigner" sign --ks "$APK_KEYSTORE" --ks-key-alias "$APK_KEY_ALIAS" --ks-pass env:APK_STORE_PASS --out "$out/Rookfall.apk" "$out/aligned.apk"
"$tool/apksigner" verify "$out/Rookfall.apk"
