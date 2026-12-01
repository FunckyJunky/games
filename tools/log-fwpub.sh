#!/bin/bash
# log-fwpub.sh: build the LOG-CUBE firmware (esp32/LogCube) and put it on the site.
#   tools/log-fwpub.sh "what's new"          build, then publish (LOG-CUBEs update themselves through ERROR-BIOS)
#   tools/log-fwpub.sh --no-build "notes"    publish the last build (/tmp/logbuild)
# Bump CUBE_VERSION in esp32/LogCube/src/log/log_config.h first: cubes install a version newer than their own.
# LOG-CUBE is for ERROR-BIOS only: it's bigger than the 3 MB slots of the plain USB layout (app3M_fat9M_16MB) and
# goes into ERROR-BIOS's 4 MB slot (app0). So: no flash.bat / manifest of its own; ERROR-BIOS loads it
# (public/cube/bios/catalog.json, id "log"). Writes public/log/flash/: log.bin and firmware.json
# ({ver, path, size, md5, notes, date}: what ERROR-BIOS and LOG-CUBE check).
set -e
G=$(cd "$(dirname "$0")/.." && pwd); S=$G/esp32/LogCube; F=$G/public/log/flash; B=/tmp/logbuild
FQBN="espressif:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,FlashMode=qio"
SLOT=4194304                                          # ERROR-BIOS's app0
BUILD=1; if [ "$1" = "--no-build" ]; then BUILD=0; shift; fi
NOTES=${1:-""}
VER=$(grep -o 'CUBE_VERSION *"[^"]*"' $S/src/log/log_config.h | grep -o '"[^"]*"' | tr -d '"')
if [ $BUILD = 1 ]; then
  CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
  arduino-cli compile --fqbn "$FQBN" ${CT:+--build-property "runtime.tools.ctags.path=$CT"} \
    --build-property "upload.maximum_size=$SLOT" --output-dir $B $S
fi
strings $B/LogCube.ino.bin | grep -q "^LOG-CUBE/$VER" || { echo "the build isn't LOG-CUBE $VER"; exit 1; }
SIZE=$(stat -c %s $B/LogCube.ino.bin)
[ $SIZE -lt $SLOT ] || { echo "too big for ERROR-BIOS's slot: $SIZE"; exit 1; }
mkdir -p $F
cp $B/LogCube.ino.bin $F/log.bin
MD5=$(md5sum $F/log.bin | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
python3 - "$F" "$VER" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, sys
f, ver, size, md5, notes, date = sys.argv[1:]
json.dump({"name": "LOG-CUBE", "ver": ver, "path": "/log/flash/log.bin", "size": int(size), "md5": md5, "notes": notes, "date": date,
           "bios": True}, open(f + "/firmware.json", "w"), indent=2)
PY
echo "published LOG-CUBE $VER ($SIZE bytes, md5 $MD5)"
