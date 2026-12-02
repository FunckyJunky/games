#!/bin/bash
# c3-fwpub.sh: build an ESP32-C3 sketch that carries ErrorLink and put it on the site. Every board on that
# channel installs it by itself within ~20 s of the deploy (see esp32/C3Link/README.md).
#   tools/c3-fwpub.sh esp32/C3Link                       build + publish on channel "main"
#   tools/c3-fwpub.sh path/to/Sketch main "what's new"   another sketch / channel
#   tools/c3-fwpub.sh --usb esp32/C3Link                 also write the USB installer (public/c3/flash/)
#   tools/c3-fwpub.sh --board 2 --usb esp32/C3Link board2  the second board's installer (link2.bin, manifest2.json):
#                                                         a board installed with it starts on channel "board2"
# Channels: main = board 1, board2 = board 2 (each board keeps its channel; the setup page can change it).
# Writes public/c3/ch/<channel>/app.bin + firmware.json {name, elf, path, size, md5, notes, date}.
# Keeps the ELF in /tmp/c3elf/<build>.elf to decode crash dumps (addr2line).
set -e -o pipefail                 # a failed compile must stop here (not publish the build before it)
G=$(cd "$(dirname "$0")/.." && pwd)
BOARD=1; if [ "$1" = "--board" ]; then BOARD=$2; shift 2; fi
USB=0; if [ "$1" = "--usb" ]; then USB=1; shift; fi
SK=$(cd "${1:?sketch folder}" && pwd); CH=${2:-main}; NOTES=${3:-""}
NAME=$(basename "$SK"); B=/tmp/c3build/$NAME-$BOARD
rm -rf "$SK/build"                 # arduino-cli also copies its output into the sketch folder: not for the repo
HW=${ARDUINO_HW:-$HOME/Arduino/hardware/espressif/esp32}
FQBN="espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs"
[[ "$CH" =~ ^[a-z0-9_-]+$ ]] || { echo "channel: a-z 0-9 - _ only"; exit 1; }
CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/*/ctags 2>/dev/null | head -1 || true)
[ -z "$CT" ] && [ -x /root/tools/ctags/ctags ] && CT=/root/tools/ctags/ctags
rm -rf "$B"
arduino-cli compile --fqbn "$FQBN" --libraries "$G/esp32/libraries" \
  ${CT:+--build-property "runtime.tools.ctags.path=$(dirname $CT)"} --build-property "compiler.cpp.extra_flags=-DLINK_BOARD=$BOARD" \
  --output-dir "$B" "$SK" 2>&1 \
  | { grep -v "^Error initializing instance\|^Downloading index\|^Downloading missing tool" || true; }
BIN=$B/$NAME.ino.bin
grep -q "ERRORLINK/1" "$BIN" || { echo "REFUSED: $NAME doesn't carry ErrorLink (ErrorLink::begin first in setup)."; exit 1; }
OUT=$G/public/c3/ch/$CH; mkdir -p "$OUT"
cp "$BIN" "$OUT/app.bin"
SIZE=$(stat -c %s "$BIN"); MD5=$(md5sum "$BIN" | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
ELF=$(python3 - "$BIN" <<'PY'
import struct, sys
b = open(sys.argv[1], 'rb').read()
assert struct.unpack_from('<I', b, 32)[0] == 0xABCD5432, 'no app description in the image'
print(b[32 + 144:32 + 176].hex())   # esp_app_desc_t.app_elf_sha256
PY
)
mkdir -p /tmp/c3elf && cp "$B/$NAME.ino.elf" "/tmp/c3elf/${ELF:0:8}.elf"
python3 - "$OUT/firmware.json" "$NAME" "$ELF" "/c3/ch/$CH/app.bin?v=${MD5:0:8}" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, sys
f, name, elf, path, size, md5, notes, date = sys.argv[1:]
json.dump({"name": name.upper()[:32], "elf": elf, "path": path, "size": int(size), "md5": md5, "notes": notes, "date": date},
          open(f, "w"), indent=2)
PY
if [ $USB = 1 ]; then
  F=$G/public/c3/flash; mkdir -p "$F"
  SUF=$([ "$BOARD" = 1 ] && echo "" || echo "$BOARD")
  cp "$BIN" "$F/link$SUF.bin"
  cp "$B/$NAME.ino.bootloader.bin" "$F/bootloader.bin"
  cp "$B/$NAME.ino.partitions.bin" "$F/partitions.bin"
  cp "$HW/tools/partitions/boot_app0.bin" "$F/boot_app0.bin"
  python3 - "$F/manifest$SUF.json" "${ELF:0:8}" "link$SUF.bin" "$BOARD" <<'PY'
import json, sys
f, ver, binf, board = sys.argv[1:]
json.dump({"name": "ERROR-LINK (ESP32-C3 OLED, board " + board + ")", "version": ver, "new_install_prompt_erase": True,
           "builds": [{"chipFamily": "ESP32-C3", "parts": [
             {"path": "bootloader.bin", "offset": 0}, {"path": "partitions.bin", "offset": 32768},
             {"path": "boot_app0.bin", "offset": 57344}, {"path": binf, "offset": 65536}]}]},
          open(f, "w"), indent=2)
PY
  echo "USB installer: public/c3/flash/"
fi
echo "published $NAME on channel '$CH': build ${ELF:0:8}, $SIZE bytes, md5 $MD5"
