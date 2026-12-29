#!/bin/bash
# jam.wasm: the FM-1 screen for the Glovia app
cd "$(dirname "$0")/.."; python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor $(cat wasm/flags) -std=gnu99 -Oz -w -s -ffunction-sections -Wl,--gc-sections -Wl,--import-symbols -o wasm/jam.wasm wasm/w.c "$@"; ls -l wasm/jam.wasm
