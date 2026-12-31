#!/bin/bash
set -euo pipefail
cd build/ios
sdk=$(xcrun --sdk iphonesimulator --show-sdk-version | tr . -)
# Keep unresponsive CoreSimulator services from using the entire CI job.
# Each invocation has a deadline, including diagnostics on a failed launch.
simctl() {
  python3 -c '
import subprocess, sys
try:
    sys.exit(subprocess.run(["xcrun", "simctl", *sys.argv[1:]], timeout=75).returncode)
except subprocess.TimeoutExpired:
    print("Timeout in simctl", sys.argv[1], file=sys.stderr)
    sys.exit(124)
' "$@"
}
device=$(simctl list devices available -j | python3 -c '
import json, sys
devices = json.load(sys.stdin)["devices"]
phones = [(os, d) for os in devices if "iOS-" in os for d in devices[os]
          if d["name"].startswith("iPhone") and d["state"] == "Shutdown"]
os, phone = min(phones, key=lambda x: (not x[0].endswith("iOS-"+sys.argv[1]),
                                      "SE" not in x[1]["name"], x[1]["name"]))
print(os, phone["name"], file=sys.stderr)
print(phone["udid"])
' "$sdk")
# If the client timed out after starting the boot, the bounded install
# retries below can still succeed once the device reaches SpringBoard.
simctl boot "$device" || {
  echo "Checking simulator state after a slow boot"
  simctl list devices | grep -F "$device" | grep -E 'Booted|Booting' || simctl boot "$device"
}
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
data=$(simctl get_app_container "$device" "$app" data)
simctl launch "$device" "$app" -smoke
for attempt in {1..120}; do
  if test -f "$data/Documents/returned"; then break; fi
  sleep 1
done
sleep 3
simctl io "$device" screenshot simulator.png
if ! test -f "$data/Documents/returned"; then
  for marker in started flight returned; do
    test -f "$data/Documents/$marker" || echo "Missing WebGL smoke marker $marker"
  done
  simctl spawn "$device" log show --last 135s --style compact --predicate 'process == "Rookfall"' | tail -50
  exit 1
fi
