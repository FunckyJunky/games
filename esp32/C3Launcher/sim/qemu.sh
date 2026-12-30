#!/bin/bash
# The launcher and an app in Espressif's ESP32-C3 emulator (no WiFi, no panel): the starts, the crashes, the way back.
#   qemu.sh <qemu-system-riscv32> [app sketch]    needs arduino-cli as tools/c3-launch.sh does
set -e
Q=$1; APP=${2:-$(dirname "$0")/SlotApp}; H=$(cd "$(dirname "$0")/.." && pwd); B=/tmp/c3qemu; mkdir -p $B
FQ="espressif:esp32:esp32c3:CDCOnBoot=default,PartitionScheme=min_spiffs,FlashMode=dio"
for s in "$H" "$APP"; do n=$(basename $s)
  arduino-cli compile --fqbn "$FQ" --libraries "$H/../libraries" --build-property runtime.tools.ctags.path=${CTAGS:-/root/tools/ctags} \
    --build-property compiler.cpp.extra_flags=-DLINK_SIM --build-path $B/$n.b --output-dir $B/$n $s > $B/$n.log 2>&1 || { tail -20 $B/$n.log; exit 1; }
done
python3 - $B $(basename "$APP") <<'PY'
import sys
B, a = sys.argv[1:]; f = bytearray(b'\xff' * 0x400000)
def put(o, p): d = open(p, 'rb').read(); f[o:o+len(d)] = d
L = B + '/C3Launcher/C3Launcher.ino'
put(0, L + '.bootloader.bin'); put(0x8000, L + '.partitions.bin')
import os; put(0xe000, os.path.expanduser('~/Arduino/hardware/espressif/esp32/tools/partitions/boot_app0.bin'))
put(0x10000, L + '.bin'); put(0x1f0000, f'{B}/{a}/{a}.ino.bin')
open(B + '/flash.bin', 'wb').write(f)
PY
# The emulator keeps old flash pages when a restart changes the slot (a real chip doesn't), so it is started afresh at every
# restart, with the flash as it was left: that shows the bootloader's part, the launcher <-> app turns.
: > $B/out.txt
for i in $(seq ${TURNS:-8}); do
  echo "--- start $i" >> $B/out.txt
  timeout 20 $Q -nographic -no-reboot -machine esp32c3 -drive file=$B/flash.bin,if=mtd,format=raw -serial file:$B/one.txt -monitor none >/dev/null 2>&1 || true
  cat $B/one.txt >> $B/out.txt
done
grep -a "^---\|launcher\]\|\[link\]\|\[sim\]\|\[oled\]\|abort\|Panic\|assert" $B/out.txt
