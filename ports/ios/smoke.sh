#!/bin/bash
set -euo pipefail
cd build/ios
sdk=$(xcrun --sdk iphonesimulator --show-sdk-version | tr . -)
device=$(xcrun simctl list devices available -j | python3 -c '
import json, sys
devices = json.load(sys.stdin)["devices"]
phones = [(os, d) for os in devices if "iOS-" in os for d in devices[os]
          if d["name"].startswith("iPhone") and d["state"] == "Shutdown"]
os, phone = min(phones, key=lambda x: (not x[0].endswith("iOS-"+sys.argv[1]),
                                      "SE" not in x[1]["name"], x[1]["name"]))
print(os, phone["name"], file=sys.stderr)
print(phone["udid"])
' "$sdk")
xcrun simctl boot "$device"
app=pl.aridlin.rookfall
# bootstatus can hang on unrelated background migrations. Wait for the
# installer service and bound each operation on a cold hosted simulator.
python3 - "$device" <<'PY'
import subprocess, sys, time
for attempt in range(6):
    try:
        subprocess.run(["xcrun","simctl","install",sys.argv[1],"Rookfall.app"],
                       check=True, timeout=30)
        break
    except (subprocess.TimeoutExpired,subprocess.CalledProcessError):
        if attempt == 5:
            raise
        time.sleep(5)
PY
data=$(xcrun simctl get_app_container "$device" "$app" data)
xcrun simctl launch "$device" "$app" -smoke
for attempt in {1..120}; do
  if test -f "$data/Documents/returned"; then break; fi
  sleep 1
done
sleep 3
xcrun simctl io "$device" screenshot simulator.png
if ! test -f "$data/Documents/returned"; then
  for marker in started flight returned; do
    test -f "$data/Documents/$marker" || echo "Missing WebGL smoke marker $marker"
  done
  xcrun simctl spawn "$device" log show --last 135s --style compact --predicate 'process == "Rookfall"' | tail -50
  exit 1
fi
