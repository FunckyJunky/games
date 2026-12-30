#!/bin/bash
# bake.sh: the hut and Glovia's own drawing code for esp32/MiniGlovia. First: tools/erroroffline/pipe/regen.py (day.gen.h, build/data; needs squashfs-tools).
set -e; cd "$(dirname "$0")"; E=../../erroroffline; O=${OUT:-/tmp/mini-glovia-bake}; mkdir -p $O
python3 - "$E" "$O" <<'P'
import sys;E,O=sys.argv[1:];s=open(E+'/app.c').read()
a="float fl=.88f+.10f*ns(ot*7,2)+.05f*ns(ot*17,4);";assert s.count(a)==1;s=s.replace(a,"float fl=.955f;")
h="for(int k=0;k<8;k++)put(X+roundf(sinf(ma)*k)";i=s.index(h);j=s.index("}",i);assert s[i:j].count("put(")==2;s=s[:i]+s[j:]   # the hands of the clock: the board draws them
open(O+'/app_still.c','w').write(s)
P
gcc -std=gnu99 -O2 -w -ffast-math -I$O -I$E -o $O/bake bake.c -lm; $O/bake $E/build/data/day.bin $O; python3 pack.py $O $E ../../../esp32/MiniGlovia
