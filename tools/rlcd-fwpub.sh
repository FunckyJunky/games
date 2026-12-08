#!/bin/bash
# rlcd-fwpub.sh: put the last CLOCK.EXE build (/tmp/rlcdbuild) on the site for the Chrome flasher at error.blue/rlcd:
# public/rlcd/programs/clock/ (+ the screen picture from esp32/RlcdClock/sim) and its entry in public/rlcd/programs.json.
# Build first (from esp32/RlcdClock):
#   arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" \
#     --build-path /tmp/rlcdbuild .
#   (cd sim && ./build.sh)
# Other programs for the board get their own folder in public/rlcd/programs/ and their own entry in programs.json.
set -e
G=$(cd "$(dirname "$0")/.." && pwd); R=$G/public/rlcd; F=$R/programs/clock; B=/tmp/rlcdbuild; S=$G/esp32/RlcdClock
VER=$(grep -o '#define CLOCK_VERSION *"[^"]*"' $S/RlcdClock.ino | grep -o '"[^"]*"' | tr -d '"')
mkdir -p $F
cp $B/RlcdClock.ino.bin $F/clock.bin
cp $B/RlcdClock.ino.partitions.bin $F/partitions.bin
cp $B/RlcdClock.ino.bootloader.bin $F/bootloader.bin
cp $B/boot_app0.bin $F/boot_app0.bin
[ -f $S/sim/out/clock.png ] && cp $S/sim/out/clock.png $F/screen.png
MD5=$(md5sum $F/clock.bin | cut -d' ' -f1); BUILT=$(date -u +%Y-%m-%d)
python3 - "$R/programs.json" "$VER" "$BUILT" "$MD5" <<'PY'
import json, os, sys
path, ver, built, md5 = sys.argv[1:]
d = json.load(open(path)) if os.path.exists(path) else {"device": "Waveshare ESP32-S3-RLCD-4.2", "chip": "ESP32-S3", "programs": []}
entry = {
  "id": "clock", "name": "CLOCK.EXE", "version": ver, "built": built, "settime": True,
  "about": "ERROR-DOS clock: big block digits, seconds bar, date, week number, room temperature and humidity, battery. "
           "KEY = 12/24h, hold KEY = paper colours, BOOT = system info. Gets its time from this computer, or from the internet over WiFi.",
  "shot": "programs/clock/screen.png", "md5": md5,
  "parts": [
    {"path": "programs/clock/bootloader.bin", "offset": 0},
    {"path": "programs/clock/partitions.bin", "offset": 32768},
    {"path": "programs/clock/boot_app0.bin", "offset": 57344},
    {"path": "programs/clock/clock.bin", "offset": 65536}]}
progs = [p for p in d["programs"] if p.get("id") != "clock"]
d["programs"] = [entry] + progs
json.dump(d, open(path, "w"), indent=2)
open(path, "a").write("\n")
PY
echo "published CLOCK.EXE $VER (md5 $MD5)"
