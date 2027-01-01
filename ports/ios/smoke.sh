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
# Give a cold simulator a bounded boot window before submitting an install.
# Background migrations can still report incomplete after the installer is ready.
simctl bootstatus "$device" || echo "Boot status incomplete, checking the installer directly"
python3 - "$device" "$app" <<'PY'
from pathlib import Path
import filecmp, subprocess, sys, time
device, app = sys.argv[1:]
bundle = Path("Rookfall.app")
def installed():
    try:
        path = subprocess.check_output(
            ["xcrun","simctl","get_app_container",device,app,"app"], text=True, timeout=15).strip()
        return bool(path) and all(filecmp.cmp(bundle / f, Path(path) / f, shallow=False)
                                  for f in ("Info.plist", "Rookfall", "game.html", "flight.html"))
    except (OSError, subprocess.SubprocessError):
        return False

for attempt in range(3):
    try:
        subprocess.run(["xcrun","simctl","install",device,str(bundle)], check=True, timeout=75)
        break
    except subprocess.TimeoutExpired:
        # The installer can finish after its client times out. Don't queue
        # another copy if the simulator already has the exact tested bytes.
        if installed():
            print("Confirmed the installed simulator bundle after a client timeout")
            break
        if attempt == 2:
            raise
    except subprocess.CalledProcessError:
        if attempt == 2:
            raise
    time.sleep(5)
PY
data=$(simctl get_app_container "$device" "$app" data)
markers="$data/Documents"
diagnose() {
  # The half-second WKWebView probe otherwise fills the entire log tail.
  simctl spawn "$device" log show --last 4m --style compact --predicate \
    'process == "Rookfall" AND category != "ProcessSuspension"' | tail -65 || true
}
# A cold simulator can leave the very first WebView blank. Allow a single
# fresh process only before the game has started. Never retry a failed
# transition or combine markers from two processes.
for pass in 1 2; do
  for marker in started flight story-return menu returned; do
    if test -f "$markers/$marker"; then
      echo "Stale smoke marker $marker before launch $pass" >&2
      exit 1
    fi
  done
  echo "Launching Rookfall smoke pass $pass"
  simctl launch "$device" "$app" -smoke
  for attempt in {1..120}; do
    if test -f "$markers/returned"; then break; fi
    sleep 1
  done
  if test "$pass" = 2 || test -f "$markers/started" || test -f "$markers/flight" || test -f "$markers/returned"; then
    break
  fi
  echo "No start marker after cold launch, collecting diagnostics and restarting once"
  simctl io "$device" screenshot simulator-cold.png
  diagnose
  simctl terminate "$device" "$app"
done
sleep 3
simctl io "$device" screenshot simulator.png
failed=0
for marker in started flight story-return menu returned; do
  if ! test -f "$markers/$marker"; then
    echo "Missing WebGL smoke marker $marker"
    failed=1
  fi
done
if test "$failed" = 1; then
  diagnose
  exit 1
fi
