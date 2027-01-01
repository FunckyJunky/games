#!/bin/bash
# build.sh: RALGRUB for the PC (tst = test build, ralgrub) and the FunKey S (ralgrub.opk).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). Voices: mkvoice.py (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/ralgrub-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -ffast-math -fno-finite-math-only"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I/opt/sdl12/include"; L="$(sdl-config --libs) -lm"
# the houses: baked once on the PC (two minutes), again when geo.h, houses.h or bake.c change
K=$(cat geo.h houses.h bake.c | sha256sum | cut -c1-16)-${Q:-160}; if [ "$(cat $O/houses.key 2>/dev/null)" != "$K" ]; then gcc -O3 -march=native -ffast-math bake.c -o $O/bake -lm -lpthread; $O/bake $O/h 0 8 ${Q:-160}; python3 - $O <<'PY'
import sys; O=sys.argv[1]; b=bytearray(); x=[]
for n in range(9): d=open(f'{O}/h-{n}.bin','rb').read(); x.append(len(b)); b+=d; b+=bytes(-len(b)%16)
open(O+'/houses.bin','wb').write(b); open(O+'/houses_idx.h','w').write('static const int HX[9] = { '+', '.join(map(str,x))+' };\n'); print('houses',len(b))
PY
echo $K > $O/houses.key; fi; F="$F -I$O -Wa,-I$O"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; [ "$1" = quick ] && exit 0
gcc -O3 $F $P main.c -o $O/ralgrub $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-auto-inc-dec -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/ralgrub.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/ralgrub.funkey $D/ralgrub; cp opk/ralgrub.funkey-s.desktop opk/ralgrub.png $D/; (cd $D && mksquashfs * $O/ralgrub.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/ralgrub.opk
${CC%gcc}objdump -d --no-show-raw-insn $O/ralgrub.funkey | grep -E 'vst1|vld1' | grep -E '\[(r[0-9]+|ip|lr|fp|sl)[^]]*\], \1\b' && { echo "wrong instruction (GCC 10, see tools/zandman/build.sh)"; exit 1; } || true
