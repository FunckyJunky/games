#!/bin/bash
# oor.sh: public/glovia/oor.wasm, the ear of the sound link. Only when toon.h or oor.c changed; "oor.sh test" also plays hundreds of packets through a small speaker, echo and noise (3 minutes).
set -e; cd "$(dirname "$0")"; O=../../public/glovia/oor.wasm; python3 -c "import ziglang" 2>/dev/null || pip install -q --break-system-packages ziglang
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -O3 -ffast-math -msimd128 -Wno-everything -s -o $O oor.c; chmod 644 $O; ls -l $O
if [ "$1" = test ]; then T=$(mktemp -d); gcc -O3 -march=native -ffast-math -w -DPROEF oor.c -o $T/oor -lm; printf '2026-12-28 09:00\tHeb je het warm genoeg?\tja\n%.0s' 1 2 3 > $T/a; head -c 2500 README.md >> $T/a; $T/oor $T/a; fi
