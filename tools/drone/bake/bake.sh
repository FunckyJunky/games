#!/bin/bash
# bake.sh: Glovia for error.blue/other/drone, drawn by her own code of the FunKey S (tools/erroroffline/app.c, "Mini Glovia"), never redrawn here.
# Out: glovia.rgba = rows of 8 poses of 72 x 72, RGBA. Rows: see POSE in bake.c.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
sed -n '/^\/\* =* Mini Glovia =* \*\//,/^static void blit(/p' ../erroroffline/app.c | sed '$d' > $T/her.h
grep -n 'u32 dk(\|u32 mix(\|float cl(\|float ss(' ../erroroffline/*.h | head
gcc -O1 -w -I$T bake.c -o $T/bake -lm && $T/bake ${1:-$T/glovia.rgba}
