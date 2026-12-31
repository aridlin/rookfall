# Android release

Use the Rookfall source release together with the Slipstream revision recorded
in `SLIPSTREAM_REVISION`. Both source archives work without Git. From the
Rookfall checkout, extract the matching Slipstream archive beside it.

```sh
revision=$(cat SLIPSTREAM_REVISION)
curl --fail -L "https://github.com/aridlin/Slipstream/archive/$revision.tar.gz" -o "../Slipstream-$revision.tar.gz"
tar -xzf "../Slipstream-$revision.tar.gz" -C ..
```

For an existing checkout, set `SLIPSTREAM_ROOT` to the absolute path instead.
The script checks its commit when Git metadata is present. Use a clean
checkout or an unmodified official archive. The Rookfall sources already
contain the story hooks. Neither build needs an earlier release.

Follow `tooling/android/README.md` in the matching Slipstream checkout to
install Android SDK 35, NDK r27c, JDK 21 and the native build tools. Keep
the build directory outside the sources. The wrapper sets `ROOK_ROOT`.

```sh
export ANDROID_HOME=/path/to/sdk
export ANDROID_NDK_HOME=/path/to/ndk/27.2.12479018
export JAVA_HOME=/path/to/jdk
export ANDROID_OUT=/path/to/existing/android-build
NATIVE_ONLY=1 sh ports/android/build.sh
```

For release packaging, configure `APK_KEYSTORE`, `APK_KEY_ALIAS` and
`APK_PASSWORD_FILE` or `APK_STORE_PASS` privately, then run
`sh ports/android/build.sh`. The output is `$ANDROID_OUT/Rookfall-Android.apk`.
Signing requires the existing Android release identity. The build verifies
the certificate, both ABIs and the updater size limit before publishing the
file to the local build directory. Use the Slipstream builder's `local`
target with your own key for an independent test installation.
