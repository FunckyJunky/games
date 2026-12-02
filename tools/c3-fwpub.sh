#!/bin/bash
# c3-fwpub.sh: the ESP32-C3 OLED boards' apps (see esp32/C3Link/README.md).
#   tools/c3-fwpub.sh esp32/C3Fire                 build the sketch as app "fire" (public/c3/apps/fire/), list it
#   tools/c3-fwpub.sh esp32/C3Fire main "notes"    ... and put it on that board's channel (main = board 1, board2 = board 2)
#   tools/c3-fwpub.sh --select bird board2         put an app that is already built on a board (no build)
#   tools/c3-fwpub.sh --usb esp32/C3Link            also write the USB installer (public/c3/flash/: link.bin, manifest.json)
#   tools/c3-fwpub.sh --board 2 --usb esp32/C3Link  the second board's installer (link2.bin, manifest2.json): starts on "board2"
# An app: public/c3/apps/<id>/app.bin + firmware.json {name, elf, path, size, md5, notes, date}; the catalog
# public/c3/apps.json (error.blue/c3/ shows it). A board's channel: public/c3/ch/<channel>/firmware.json, a copy of its
# app's (the boards read that every 20 s; "elf" tells them which build it is). The page error.blue/c3/ can send an
# app to a board too (with the lock code): src/c3.js serves a channel's firmware.json as the app chosen last, the
# page's pick (D1) or this repo's ("sel" time), always with the app's newest build. The id is the sketch folder's name
# without "C3", in small letters; the sketch says its name and what it is in a "// C3APP: NAME | what it is" line
# (and "// C3PAGE: http://..." for its own page). Builds without ErrorLink are refused.
# Keeps each build's ELF in /tmp/c3elf/<build>.elf to decode crash dumps (addr2line): a board tells its last crash
# in /api/c3/status "crash" (ErrorLink's panic hook): decode its pc and stack addresses with that build's ELF.
set -e -o pipefail                 # a failed compile must stop here (not publish the build before it)
G=$(cd "$(dirname "$0")/.." && pwd)
A=$G/public/c3/apps
select_app() {                     # select_app <id> <channel>: that board runs that app
  local id=$1 ch=$2
  [[ "$ch" =~ ^[a-z0-9_-]+$ ]] || { echo "channel: a-z 0-9 - _ only"; exit 1; }
  [ -f "$A/$id/firmware.json" ] || { echo "no app '$id' (built ones: $(ls $A | tr '\n' ' '))"; exit 1; }
  mkdir -p "$G/public/c3/ch/$ch"
  python3 - "$A/$id/firmware.json" "$G/public/c3/ch/$ch/firmware.json" "$id" <<'PY'
import json, sys
src, dst, app = sys.argv[1:]
import datetime
j = json.load(open(src)); j["app"] = app
j["sel"] = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")   # chosen now: newer than a pick on the page
json.dump(j, open(dst, "w"), indent=2)
PY
  rm -f "$G/public/c3/ch/$ch/app.bin"
  echo "channel '$ch' now runs '$id'"
}
if [ "$1" = "--select" ]; then select_app "${2:?app id}" "${3:?channel}"; exit 0; fi

BOARD=1; if [ "$1" = "--board" ]; then BOARD=$2; shift 2; fi
USB=0; if [ "$1" = "--usb" ]; then USB=1; shift; fi
SK=$(cd "${1:?sketch folder}" && pwd); CH=${2:-}; NOTES=${3:-""}
NAME=$(basename "$SK"); B=/tmp/c3build/$NAME-$BOARD
ID=$(echo "$NAME" | sed 's/^C3//' | tr 'A-Z' 'a-z')
rm -rf "$SK/build"                 # arduino-cli also copies its output into the sketch folder: not for the repo
HW=${ARDUINO_HW:-$HOME/Arduino/hardware/espressif/esp32}
FQBN="espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs"
CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/*/ctags 2>/dev/null | head -1 || true)
[ -z "$CT" ] && [ -x /root/tools/ctags/ctags ] && CT=/root/tools/ctags/ctags
rm -rf "$B"
arduino-cli compile --fqbn "$FQBN" --libraries "$G/esp32/libraries" \
  ${CT:+--build-property "runtime.tools.ctags.path=$(dirname $CT)"} --build-property "compiler.cpp.extra_flags=-DLINK_BOARD=$BOARD" \
  --output-dir "$B" "$SK" 2>&1 \
  | { grep -v "^Error initializing instance\|^Downloading index\|^Downloading missing tool" || true; }
rm -rf "$SK/build"
BIN=$B/$NAME.ino.bin
grep -q "ERRORLINK/1" "$BIN" || { echo "REFUSED: $NAME doesn't carry ErrorLink (ErrorLink::begin first in setup)."; exit 1; }
SIZE=$(stat -c %s "$BIN"); MD5=$(md5sum "$BIN" | cut -d' ' -f1); DATE=$(date -u +%Y-%m-%dT%H:%MZ)
ELF=$(python3 - "$BIN" <<'PY'
import struct, sys
b = open(sys.argv[1], 'rb').read()
assert struct.unpack_from('<I', b, 32)[0] == 0xABCD5432, 'no app description in the image'
print(b[32 + 144:32 + 176].hex())   # esp_app_desc_t.app_elf_sha256
PY
)
mkdir -p /tmp/c3elf && cp "$B/$NAME.ino.elf" "/tmp/c3elf/${ELF:0:8}.elf"
if [ $USB = 1 ]; then                # the USB installer: the base, with the bootloader and partitions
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
  echo "USB installer: public/c3/flash/ (board $BOARD)"
  [ "$BOARD" != 1 ] && { echo "built ${ELF:0:8} for board $BOARD's installer only"; exit 0; }
fi
# the app: its files and its line in the catalog
mkdir -p "$A/$ID"
cp "$BIN" "$A/$ID/app.bin"
python3 - "$G/public/c3" "$ID" "$SK/$NAME.ino" "$ELF" "$SIZE" "$MD5" "$NOTES" "$DATE" <<'PY'
import json, os, re, sys
root, app, ino, elf, size, md5, notes, date = sys.argv[1:]
src = open(ino, encoding="utf-8").read()
m = re.search(r'//\s*C3APP:\s*([^|\n]+)\|\s*(.+)', src)
name, desc = (m.group(1).strip(), m.group(2).strip()) if m else (app.upper(), "")
pm = re.search(r'//\s*C3PAGE:\s*(\S+)', src)
fw = {"name": name, "elf": elf, "path": "/c3/apps/%s/app.bin?v=%s" % (app, md5[:8]), "size": int(size), "md5": md5,
      "notes": notes, "date": date}
json.dump(fw, open(os.path.join(root, "apps", app, "firmware.json"), "w"), indent=2)
cat_f = os.path.join(root, "apps.json")
cat = json.load(open(cat_f)) if os.path.exists(cat_f) else {"apps": []}
e = next((a for a in cat["apps"] if a["id"] == app), None)
if not e:
    e = {"id": app}
    cat["apps"].append(e)
e.update({"name": name, "desc": desc, "page": pm.group(1) if pm else "", "build": elf[:8], "size": int(size), "date": date,
          "sketch": "esp32/" + os.path.basename(os.path.dirname(ino))})
if notes: e["notes"] = notes
json.dump(cat, open(cat_f, "w"), indent=2)
PY
echo "built app '$ID': build ${ELF:0:8}, $SIZE bytes, md5 $MD5"
if [ -n "$CH" ]; then select_app "$ID" "$CH"; fi
