#!/bin/bash
# Run from the repository root on macOS after building or fetching the web runtime.
set -euo pipefail
out="$PWD/build/ios"
mkdir -p "$out"
# CI and source archives can reuse the pinned browser distribution.
# Local builds can supply the three web files in public/slipstream.
if [[ ! -d public/slipstream ]]; then
  file="$out/Slipstream-Web.zip"
  curl -fsSL --retry 3 "https://raw.githubusercontent.com/aridlin/Slipstream/4943e1e4f42f9e40563dcf7425041015d2edcb1c/Slipstream-Web.zip" -o "$file"
  printf '%s  %s\n' '4ecccc028ce2013f27d66ea736ab8c2bf5186d9c70012bbcfbbd8269f4715f9c' "$file" | shasum -a 256 -c -
  unzip -oq "$file" index.html slipstream.js slipstream.wasm -d public/slipstream
fi
build_app() {
  local sdk="$1" target="$2" app="$3"
  python3 ports/ios/pack.py "$app" "$sdk"
  cp FONT-LICENSE.txt "$app/"
  plutil -lint "$app/Info.plist"
  xcrun --sdk macosx swift ports/ios/icons.swift "$app"
  xcrun --sdk "$sdk" swiftc -parse-as-library -target "$target" \
    -sdk "$(xcrun --sdk "$sdk" --show-sdk-path)" -O ports/ios/Rookfall.swift -o "$app/Rookfall"
  file "$app/Rookfall"
}

case "${1:-device}" in
  device)
    build_app iphoneos arm64-apple-ios16.0 "$out/Payload/Rookfall.app"
    ditto -c -k --keepParent "$out/Payload" "$out/Rookfall-iOS-unsigned.ipa"
    unzip -tq "$out/Rookfall-iOS-unsigned.ipa"
    ;;
  simulator)
    build_app iphonesimulator "$(uname -m)-apple-ios16.0-simulator" "$out/Rookfall.app"
    codesign --force --sign - "$out/Rookfall.app"
    ;;
  *) echo "Use device or simulator"; exit 1 ;;
esac
