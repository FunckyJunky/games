#!/bin/bash
# online.sh: the engine of this day for error.online (public/error.online), the same hut on the phone. The sound comes out of the OPK that pub.sh put on the site, so only the
# engine and day.json change every day. Needs: pip install ziglang. pub.sh runs it after the OPK is in the catalog.
set -e; cd "$(dirname "$0")/.."; W=../../public/error.online
python3 -c "import ziglang" 2>/dev/null || pip install -q --break-system-packages ziglang
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -DWEB -DONLINE -O2 -ffast-math -msimd128 -Wno-everything -s -o build/online.wasm app.c
bash ../glovia/build.sh   # the preview on error.blue/glovia, the same screen as in this OPK
python3 pipe/zinnen.py; python3 pipe/songs.py; cp build/online.wasm $W/eo.wasm; chmod 644 $W/eo.wasm; python3 pipe/online.py
