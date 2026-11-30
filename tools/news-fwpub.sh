#!/bin/bash
# news-fwpub.sh: build the NEWS-CUBE firmware (esp32/NewsCube) and put it on the site.
#   tools/news-fwpub.sh "what's new"          build, then publish (NEWS-CUBEs update themselves over WiFi)
#   tools/news-fwpub.sh --no-build "notes"    publish the last build (/tmp/newsbuild)
# Bump CUBE_VERSION in esp32/NewsCube/src/news/news_config.h first: cubes install a version newer than their own.
# Writes public/news/flash/: news.bin, bootloader.bin, partitions.bin, boot_app0.bin (USB installer),
# NEWS-CUBE-flash.zip (flash.bat + the files), manifest.json (ESP Web Tools) and firmware.json ({ver, path, size, md5, notes, date}: what NEWS-CUBEs check,
# and what ERROR-CUBE 1.5.6+ installs from UPDATE > FW Other > NEWS-CUBE).
set -e
G=$(cd "$(dirname "$0")/.." && pwd); S=$G/esp32/NewsCube; F=$G/public/news/flash; B=/tmp/newsbuild
HW=${ARDUINO_HW:-$HOME/Arduino/hardware/espressif/esp32}
FQBN="espressif:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,FlashMode=qio"
BUILD=1; if [ "$1" = "--no-build" ]; then BUILD=0; shift; fi
NOTES=${1:-""}
VER=$(grep -o 'CUBE_VERSION *"[^"]*"' $S/src/news/news_config.h | grep -o '"[^"]*"' | tr -d '"')
if [ $BUILD = 1 ]; then
  CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
  arduino-cli compile --fqbn "$FQBN" ${CT:+--build-property "runtime.tools.ctags.path=$CT"} --output-dir $B $S
fi
strings $B/NewsCube.ino.bin | grep -q "^NEWS-CUBE/$VER" || { echo "the build isn't NEWS-CUBE $VER"; exit 1; }
mkdir -p $F
cp $B/NewsCube.ino.bin $F/news.bin
cp $B/NewsCube.ino.bootloader.bin $F/bootloader.bin
cp $B/NewsCube.ino.partitions.bin $F/partitions.bin
cp $HW/tools/partitions/boot_app0.bin $F/boot_app0.bin
SIZE=$(stat -c %s $F/news.bin); MD5=$(md5sum $F/news.bin | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
python3 - "$F" "$VER" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, sys
f, ver, size, md5, notes, date = sys.argv[1:]
json.dump({"name": "NEWS-CUBE", "ver": ver, "path": "/news/flash/news.bin", "size": int(size), "md5": md5, "notes": notes, "date": date},
          open(f + "/firmware.json", "w"), indent=2)
m = {"name": "NEWS-CUBE", "version": ver, "new_install_prompt_erase": True, "builds": [{"chipFamily": "ESP32-S3", "parts": [
  {"path": "bootloader.bin", "offset": 0}, {"path": "partitions.bin", "offset": 32768},
  {"path": "boot_app0.bin", "offset": 57344}, {"path": "news.bin", "offset": 65536}]}]}
json.dump(m, open(f + "/manifest.json", "w"), indent=2)
PY
# flash.bat + the four files in one zip, for USB without a browser (esp32/NewsCube/flash)
python3 - "$F" "$S/flash" "$VER" <<'PY'
import os, sys, zipfile
f, src, ver = sys.argv[1:]
d = "NEWS-CUBE-" + ver + "/"
with zipfile.ZipFile(f + "/NEWS-CUBE-flash.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n in ("flash.bat", "README.txt"): z.write(os.path.join(src, n), d + n)
    for n in ("bootloader.bin", "partitions.bin", "boot_app0.bin", "news.bin"): z.write(os.path.join(f, n), d + n)
PY
echo "published NEWS-CUBE $VER ($SIZE bytes, md5 $MD5)"
