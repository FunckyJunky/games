#!/bin/bash
# tolk-fwpub.sh: build the TOLK-CUBE firmware (esp32/TolkCube) and put it on the site.
#   tools/tolk-fwpub.sh "what's new"          build, then publish (TOLK-CUBEs update themselves through ERROR-BIOS)
#   tools/tolk-fwpub.sh --no-build "notes"    publish the last build (/tmp/tolkbuild)
# Bump CUBE_VERSION in esp32/TolkCube/src/tolk/tolk_config.h first: cubes install a version newer than their own.
# TOLK-CUBE is for ERROR-BIOS only (like MUSIC-CUBE): it goes into ERROR-BIOS's 4 MB slot (app0), so no flash.bat of
# its own; ERROR-BIOS loads it (public/cube/bios/catalog.json, id "tolk"). Writes public/tolk/flash/: tolk.bin and
# firmware.json ({ver, path, size, md5, notes, date}: what ERROR-BIOS and TOLK-CUBE check).
# The dictionary itself (public/tolk/data) is made by tools/tolk/build_tolk.py (see tools/tolk/fetch_sources.sh).
set -e
G=$(cd "$(dirname "$0")/.." && pwd); S=$G/esp32/TolkCube; F=$G/public/tolk/flash; B=/tmp/tolkbuild
FQBN="espressif:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,FlashMode=qio"
SLOT=4194304                                          # ERROR-BIOS's app0
BUILD=1; if [ "$1" = "--no-build" ]; then BUILD=0; shift; fi
NOTES=${1:-""}
VER=$(grep -o 'CUBE_VERSION *"[^"]*"' $S/src/tolk/tolk_config.h | grep -o '"[^"]*"' | tr -d '"')
if [ $BUILD = 1 ]; then
  CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
  arduino-cli compile --fqbn "$FQBN" ${CT:+--build-property "runtime.tools.ctags.path=$CT"} \
    --build-property "upload.maximum_size=$SLOT" --output-dir $B $S
fi
strings $B/TolkCube.ino.bin | grep -q "^TOLK-CUBE/$VER" || { echo "the build isn't TOLK-CUBE $VER"; exit 1; }
SIZE=$(stat -c %s $B/TolkCube.ino.bin)
[ $SIZE -lt $SLOT ] || { echo "too big for ERROR-BIOS's slot: $SIZE"; exit 1; }
mkdir -p $F
cp $B/TolkCube.ino.bin $F/tolk.bin
MD5=$(md5sum $F/tolk.bin | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
python3 - "$F" "$VER" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, sys
f, ver, size, md5, notes, date = sys.argv[1:]
json.dump({"name": "TOLK-CUBE", "ver": ver, "path": "/tolk/flash/tolk.bin", "size": int(size), "md5": md5, "notes": notes, "date": date,
           "bios": True}, open(f + "/firmware.json", "w"), indent=2)
PY
echo "published TOLK-CUBE $VER ($SIZE bytes, md5 $MD5)"
