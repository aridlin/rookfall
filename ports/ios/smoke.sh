#!/bin/bash
set -euo pipefail
cd build/ios
device=$(xcrun simctl list devices available -j | python3 -c '
import json, sys
devices = json.load(sys.stdin)["devices"]
print(next(d["udid"] for os in sorted(devices, reverse=True) for d in devices[os]
           if "iOS-" in os and d["name"].startswith("iPhone") and d["state"]=="Shutdown"))
')
xcrun simctl boot "$device"
xcrun simctl bootstatus "$device" -b
app=pl.aridlin.rookfall
xcrun simctl install "$device" Rookfall.app
data=$(xcrun simctl get_app_container "$device" "$app" data)
xcrun simctl launch "$device" "$app" -smoke
for attempt in {1..75}; do
  if test -f "$data/Documents/started"; then break; fi
  sleep 1
done
sleep 3
xcrun simctl io "$device" screenshot simulator.png
test -f "$data/Documents/started"
