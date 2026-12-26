#!/bin/bash
# web.sh: the same app as a page for the browser, in build/web (preview on the phone). Needs: pip install ziglang; first make.py.
set -e; cd "$(dirname "$0")/.."; W=build/web; rm -rf $W; mkdir -p $W; cp build/data/*.mp3 $W/; cp web.html $W/index.html
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -DWEB -O3 -ffast-math -msimd128 -Wno-everything -o build/eo.wasm app.c
python3 - <<'P'
import gzip,base64
f=lambda p:base64.b64encode(gzip.compress(open(p,'rb').read(),9)).decode()
open('build/web/engine.js','w').write('window.ENGINE="%s";window.DATA="%s";'%(f('build/eo.wasm'),f('build/data/day.bin')))
P
du -sh $W
