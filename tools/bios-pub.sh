#!/bin/bash
# bios-pub.sh: build ERROR-BIOS (esp32/CubeBios) and put it on the site with the USB installer.
#   tools/bios-pub.sh "notes"            build, then publish
#   tools/bios-pub.sh --no-build "notes" publish the last build (/tmp/biosbuild)
# Writes public/cube/bios/: bios.bin, bootloader.bin, partitions.bin, boot_app0.bin, firmware.json ({ver, path, size,
# md5, notes, date}) and ERROR-BIOS-flash.zip: flash.bat + README.txt + those + news.bin (NEWS-CUBE, from
# public/news/flash/news.bin: run tools/news-fwpub.sh first when NEWS-CUBE changed). catalog.json (the firmware
# list ERROR-BIOS shows) is written by hand.
set -e
G=$(cd "$(dirname "$0")/.." && pwd); S=$G/esp32/CubeBios; F=$G/public/cube/bios; B=/tmp/biosbuild
HW=${ARDUINO_HW:-$HOME/Arduino/hardware/espressif/esp32}
FQBN="espressif:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,FlashMode=qio"
BUILD=1; if [ "$1" = "--no-build" ]; then BUILD=0; shift; fi
NOTES=${1:-""}
VER=$(grep -o 'BIOS_VERSION *"[^"]*"' $S/bios.h | grep -o '"[^"]*"' | tr -d '"')
if [ $BUILD = 1 ]; then
  CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
  arduino-cli compile --fqbn "$FQBN" ${CT:+--build-property "runtime.tools.ctags.path=$CT"} --output-dir $B $S
fi
SZ=$(stat -c %s $B/CubeBios.ino.bin); [ $SZ -lt 2097152 ] || { echo "ERROR-BIOS is $SZ bytes: more than its 2 MB"; exit 1; }
python3 $HW/tools/gen_esp32part.py $B/CubeBios.ino.partitions.bin | grep -q "factory,app,factory,0x10000,2M" || { echo "the build has the wrong partitions"; exit 1; }
mkdir -p $F
cp $B/CubeBios.ino.bin $F/bios.bin
cp $B/CubeBios.ino.bootloader.bin $F/bootloader.bin
cp $B/CubeBios.ino.partitions.bin $F/partitions.bin
cp $HW/tools/partitions/boot_app0.bin $F/boot_app0.bin
MD5=$(md5sum $F/bios.bin | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
python3 - "$F" "$VER" "$SZ" "$MD5" "$NOTES" "$DATE" "$S/flash" "$G/public/news/flash/news.bin" <<'PY'
import json, os, sys, zipfile
f, ver, size, md5, notes, date, src, news = sys.argv[1:]
json.dump({"name": "ERROR-BIOS", "ver": ver, "path": "/cube/bios/bios.bin", "size": int(size), "md5": md5, "notes": notes, "date": date},
          open(f + "/firmware.json", "w"), indent=2)
d = "ERROR-BIOS-" + ver + "/"
with zipfile.ZipFile(f + "/ERROR-BIOS-flash.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n in ("flash.bat", "README.txt"): z.write(os.path.join(src, n), d + n)
    for n in ("bootloader.bin", "partitions.bin", "boot_app0.bin", "bios.bin"): z.write(os.path.join(f, n), d + n)
    z.write(news, d + "news.bin")
PY
echo "published ERROR-BIOS $VER ($SZ bytes, md5 $MD5)"
