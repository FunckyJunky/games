#!/bin/bash
# c3-launch.sh: apps for the LAUNCHER (esp32/C3Launcher/README.md): the ESP32-C3 board with the 16x16 LED panel.
#   tools/c3-launch.sh esp32/C3Pet                   build the app "pet" and put it on the launcher's list
#   tools/c3-launch.sh --send esp32/C3Pet ["notes"]  ... and send it to the board (it installs it within 20 s, or when it comes on)
#   tools/c3-launch.sh --select pet [launch2]        send an app that is already built
#   tools/c3-launch.sh --launcher [2]                the launcher itself, of CLOUD MATRIX 1 (or 2): its USB installer (public/c3/flash/launcher.bin,
#                                                    launcher2.bin); that board then is that one: channel "launch" (or "launch2")
# Then commit and push to main: the site deploys, the board does the rest. An app: public/c3/launch/apps/<id>/app.bin +
# firmware.json; the list public/c3/launch/apps.json. The id is the folder's name without "C3"; name and text from the
# sketch's "// C3APP: NAME | what it is" line (or the "app.txt" next to it); its picture from icon.txt (16 x 16 letters 0-f, the colours in launch_fx.h).
# Refused: a build that can't be in the slot (no ErrorLink::begin() and no LinkSlot.h) and one that doesn't fit.
set -e -o pipefail
G=$(cd "$(dirname "$0")/.." && pwd); L=$G/public/c3/launch
select_app() {
  local id=$1 ch=${2:-launch}
  [[ "$ch" =~ ^launch[2-9]?$ ]] || { echo "channel: launch, launch2..9"; exit 1; }
  [ -f "$L/apps/$id/firmware.json" ] || { echo "no app '$id' (there are: $(ls $L/apps | tr '\n' ' '))"; exit 1; }
  mkdir -p "$G/public/c3/ch/$ch"
  python3 - "$L/apps/$id/firmware.json" "$G/public/c3/ch/$ch/firmware.json" "$id" <<'PY'
import json, sys, datetime
src, dst, app = sys.argv[1:]
j = json.load(open(src)); j["app"] = app
j["sel"] = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
json.dump(j, open(dst, "w"), indent=2)
PY
  echo "sent: '$ch' gets '$id'"
}
if [ "$1" = "--select" ]; then select_app "${2:?app id}" "$3"; exit 0; fi
SEND=0; if [ "$1" = "--send" ]; then SEND=1; shift; fi
LAUNCHER=0; if [ "$1" = "--launcher" ]; then LAUNCHER=${2:-1}; set -- "$G/esp32/C3Launcher"; fi
SK=$(cd "${1:?sketch folder}" && pwd); NOTES=${2:-""}; NAME=$(basename "$SK"); B=/tmp/c3launch/$NAME
ID=$(echo "$NAME" | sed 's/^C3//' | tr 'A-Z' 'a-z')
HW=${ARDUINO_HW:-$HOME/Arduino/hardware/espressif/esp32}
CT=$(ls -d $HOME/.arduino15/packages/builtin/tools/ctags/*/ctags 2>/dev/null | head -1 || true)
[ -z "$CT" ] && [ -x /root/tools/ctags/ctags ] && CT=/root/tools/ctags/ctags
rm -rf "$B"
arduino-cli compile --fqbn "espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs" --libraries "$G/esp32/libraries" \
  ${CT:+--build-property "runtime.tools.ctags.path=$(dirname $CT)"} $([ $LAUNCHER -gt 0 ] && echo --build-property compiler.cpp.extra_flags=-DLAUNCH_BOARD=$LAUNCHER) --output-dir "$B" "$SK" 2>&1 \
  | { grep -v "^Error initializing instance\|^Downloading" || true; }
rm -rf "$SK/build"
BIN=$B/$NAME.ino.bin
grep -aq "C3SLOT/1" "$BIN" || { echo "REFUSED: $NAME needs ErrorLink::begin() first in setup(), or #include <LinkSlot.h>"; exit 1; }
[ $(stat -c %s "$BIN") -le 1966080 ] || { echo "REFUSED: too big for the slot"; exit 1; }
python3 - "$G" "$SK" "$NAME" "$ID" "$BIN" "$LAUNCHER" "$NOTES" <<'PY'
import datetime, hashlib, json, os, re, shutil, struct, sys
G, sk, name, app, binf, launcher, notes = sys.argv[1:]
b = open(binf, 'rb').read()
assert struct.unpack_from('<I', b, 32)[0] == 0xABCD5432, 'no app description in the image'
elf, md5 = b[32 + 144:32 + 176].hex(), hashlib.md5(b).hexdigest()
date = datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
if launcher != '0':
    suf = '' if launcher == '1' else launcher
    F = G + '/public/c3/flash/'
    shutil.copy(binf, F + f'launcher{suf}.bin')
    json.dump({"name": f"CLOUD MATRIX {launcher} (ESP32-C3 OLED + 16x16 panel on GPIO3): one app at a time, over WiFi", "version": elf[:8],
               "new_install_prompt_erase": False, "builds": [{"chipFamily": "ESP32-C3", "parts": [
                 {"path": "bootloader.bin", "offset": 0}, {"path": "partitions.bin", "offset": 32768},
                 {"path": "boot_app0.bin", "offset": 57344}, {"path": f"launcher{suf}.bin", "offset": 65536}]}]},
              open(F + f'manifest-launcher{suf}.json', 'w'), indent=2)
    for part in ('bootloader', 'partitions'):
        same = open(F + part + '.bin', 'rb').read() == open(binf.replace('.ino.bin', '.ino.' + part + '.bin'), 'rb').read()
        print(part, 'same as the installer\'s' if same else 'DIFFERS from public/c3/flash (shared by every C3 installer): check it')
    print('launcher', elf[:8], len(b), 'bytes'); sys.exit()
txt = os.path.join(sk, 'app.txt')
src = open(txt if os.path.exists(txt) else os.path.join(sk, name + '.ino'), encoding='utf-8').read()
m = re.search(r'C3APP:\s*([^|\n]+)\|\s*(.+)', src)
nm, desc = (m.group(1).strip(), m.group(2).strip()) if m else (app.upper(), '')
pm = re.search(r'//\s*C3PAGE:\s*(\S+)', src)
icon = ''.join(open(os.path.join(sk, 'icon.txt')).read().split()) if os.path.exists(os.path.join(sk, 'icon.txt')) else ''
assert not icon or re.fullmatch('[0-9a-f]{256}', icon), 'icon.txt: 16 rows of 16 letters 0-f'
D = f'{G}/public/c3/launch/apps/{app}'; os.makedirs(D, exist_ok=True)
shutil.copy(binf, D + '/app.bin')
json.dump({"name": nm, "elf": elf, "path": f"/c3/launch/apps/{app}/app.bin?v={md5[:8]}", "size": len(b), "md5": md5,
           "notes": notes, "date": date, "icon": icon}, open(D + '/firmware.json', 'w'), indent=2)
cf = G + '/public/c3/launch/apps.json'
cat = json.load(open(cf)) if os.path.exists(cf) else {"apps": []}
e = next((a for a in cat['apps'] if a['id'] == app), None)
if not e: e = {"id": app}; cat['apps'].append(e)
e.update({"name": nm, "desc": desc, "page": pm.group(1) if pm else "", "build": elf[:8], "size": len(b), "date": date,
          "sketch": "esp32/" + name, "icon": icon})
json.dump(cat, open(cf, 'w'), indent=2)
print(f"app '{app}': build {elf[:8]}, {len(b)} bytes")
PY
mkdir -p /tmp/c3elf && cp "$B/$NAME.ino.elf" "/tmp/c3elf/$NAME.elf"
if [ $SEND = 1 ]; then select_app "$ID"; fi
