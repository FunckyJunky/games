#!/bin/bash
# build.sh: public/error.online/kijk.wasm, the preview on error.blue/glovia. pipe/online.sh runs it with every day; needs day.gen.h in tools/erroroffline (pipe/make.py or pipe/regen.py).
set -e; cd "$(dirname "$0")"; O=../../public/error.online/kijk.wasm; python3 -c "import ziglang" 2>/dev/null || pip install -q --break-system-packages ziglang
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -DWEB -O2 -ffast-math -msimd128 -Wno-everything -s -o $O kijk.c; chmod 644 $O; ls -l $O
