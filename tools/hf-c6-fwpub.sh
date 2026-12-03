#!/bin/bash
# hf-c6-fwpub.sh: put the last C6 AMOLED build (/tmp/hfbuild-c6) on the site: the Chrome flasher's files
# (public/thuisfront/amoled/flash) + src/hf_firmware_c6.js (C6 boards update over WiFi from it).
# Build first (from esp32/HomeFront):
#   arduino-cli compile --fqbn espressif:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=min_spiffs,FlashSize=16M \
#     --build-path /tmp/hfbuild-c6 .
set -e
G=$(cd "$(dirname "$0")/.." && pwd); F=$G/public/thuisfront/amoled/flash; B=/tmp/hfbuild-c6
VER=$(grep -o 'HF_VERSION *"[^"]*"' $G/esp32/HomeFront/config.h | grep -o '"[^"]*"' | tr -d '"')
mkdir -p $F
cp $B/HomeFront.ino.bin $F/homefront-c6.bin
cp $B/HomeFront.ino.partitions.bin $F/partitions.bin
cp $B/HomeFront.ino.bootloader.bin $F/bootloader.bin
cp $B/boot_app0.bin $F/boot_app0.bin
SIZE=$(stat -c %s $F/homefront-c6.bin); MD5=$(md5sum $F/homefront-c6.bin | cut -d' ' -f1); BUILT=$(date -u +%Y-%m-%d)
cat > $F/manifest.json <<JSON
{
  "name": "HOME FRONT for the ESP32-C6-Touch-AMOLED-1.8",
  "version": "$VER",
  "built": "$BUILT",
  "chip": "ESP32-C6",
  "md5": "$MD5",
  "parts": [
    { "path": "bootloader.bin", "offset": 0 },
    { "path": "partitions.bin", "offset": 32768 },
    { "path": "boot_app0.bin", "offset": 57344 },
    { "path": "homefront-c6.bin", "offset": 65536 }
  ]
}
JSON
cat > $G/src/hf_firmware_c6.js <<JS
// The newest HOME FRONT firmware for the ESP32-C6 AMOLED board (written by tools/hf-c6-fwpub.sh). Boards that say
// hw "c6-amoled-1.8" and run an older version get {t:"ota"} with this when they connect.
export const FIRMWARE_C6 = { ver: "$VER", path: "/thuisfront/amoled/flash/homefront-c6.bin", size: $SIZE, md5: "$MD5" };
JS
echo "published C6 firmware $VER ($SIZE bytes, md5 $MD5)"
