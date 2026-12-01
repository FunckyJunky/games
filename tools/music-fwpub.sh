#!/bin/bash
# music-fwpub.sh: build the MUSIC-CUBE firmware (esp32/MusicCube) and put it on the site.
#   tools/music-fwpub.sh "what's new"          build, then publish (MUSIC-CUBEs update themselves through ERROR-BIOS)
#   tools/music-fwpub.sh --no-build "notes"    publish the last build (/tmp/musicbuild)
# Bump CUBE_VERSION in esp32/MusicCube/src/music/music_config.h first: cubes install a version newer than their own.
# MUSIC-CUBE is for ERROR-BIOS only: it's bigger than the 3 MB slots of the plain USB layout (app3M_fat9M_16MB) and
# goes into ERROR-BIOS's 4 MB slot (app0). So: no flash.bat / manifest of its own; ERROR-BIOS loads it
# (public/cube/bios/catalog.json, id "music"). Writes public/music/flash/: music.bin and firmware.json
# ({ver, path, size, md5, notes, date}: what ERROR-BIOS and MUSIC-CUBE check).
set -e
G=$(cd "$(dirname "$0")/.." && pwd); S=$G/esp32/MusicCube; F=$G/public/music/flash; B=/tmp/musicbuild
FQBN="espressif:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,FlashMode=qio"
SLOT=4194304                                          # ERROR-BIOS's app0
BUILD=1; if [ "$1" = "--no-build" ]; then BUILD=0; shift; fi
NOTES=${1:-""}
VER=$(grep -o 'CUBE_VERSION *"[^"]*"' $S/src/music/music_config.h | grep -o '"[^"]*"' | tr -d '"')
if [ $BUILD = 1 ]; then
  CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
  arduino-cli compile --fqbn "$FQBN" ${CT:+--build-property "runtime.tools.ctags.path=$CT"} \
    --build-property "upload.maximum_size=$SLOT" --output-dir $B $S
fi
strings $B/MusicCube.ino.bin | grep -q "^MUSIC-CUBE/$VER" || { echo "the build isn't MUSIC-CUBE $VER"; exit 1; }
SIZE=$(stat -c %s $B/MusicCube.ino.bin)
[ $SIZE -lt $SLOT ] || { echo "too big for ERROR-BIOS's slot: $SIZE"; exit 1; }
mkdir -p $F
cp $B/MusicCube.ino.bin $F/music.bin
MD5=$(md5sum $F/music.bin | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
python3 - "$F" "$VER" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, sys
f, ver, size, md5, notes, date = sys.argv[1:]
json.dump({"name": "MUSIC-CUBE", "ver": ver, "path": "/music/flash/music.bin", "size": int(size), "md5": md5, "notes": notes, "date": date,
           "bios": True}, open(f + "/firmware.json", "w"), indent=2)
PY
echo "published MUSIC-CUBE $VER ($SIZE bytes, md5 $MD5)"
