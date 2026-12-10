#!/usr/bin/env bash
# Copies the shared battery module (esp32/common/rlcd_battery) into every RLCD sketch.
set -e
cd "$(dirname "$0")/.."
for d in esp32/RlcdClock esp32/RlcdVisual esp32/RlcdMusic esp32/RlcdRadio esp32/RlcdVoyage esp32/RlcdMp3 esp32/HomeFront; do
  cp esp32/common/rlcd_battery/battery.h esp32/common/rlcd_battery/battery.cpp "$d/"
  echo "battery -> $d"
done
