#!/bin/bash
# foot.sh: ../foot.png, ../him.png, ../leeg.png. Her poses come out of her own code (tools/erroroffline/app.c), never redrawn here.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); sed -n '/^\/\* =* Mini Glovia =* \*\//,/^static void blit(/p' ../../erroroffline/app.c | sed '$d' > $T/her.h
gcc -O1 -w -I$T foot.c -o $T/foot -lm; $T/foot $T/her.rgba; python3 foot.py $T/her.rgba "$PWD/.."
