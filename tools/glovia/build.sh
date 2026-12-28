#!/bin/bash
# build.sh: public/glovia/kijk.wasm, the living picture of her hut on error.blue/glovia. Only needed when the hut or her clothes change (tools/erroroffline). Needs day.gen.h there (pipe/regen.py).
set -e; cd "$(dirname "$0")"; python3 -c "import ziglang" 2>/dev/null || pip install -q --break-system-packages ziglang
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -DWEB -DONLINE -O2 -ffast-math -msimd128 -Wno-everything -s -o ../../public/glovia/kijk.wasm kijk.c; chmod 644 ../../public/glovia/kijk.wasm; ls -l ../../public/glovia/kijk.wasm
