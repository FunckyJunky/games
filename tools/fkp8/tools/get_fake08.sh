#!/bin/bash
# get_fake08.sh - fetch fake-08 at the pinned commit, with its z8lua submodule, into ./fake08 and patch it for the FunKey
set -e
cd "$(dirname "$0")/.."
C=814991a2571ad3970e386cef48f3b148aa1c27b9
rm -rf /tmp/fake08-src fake08 && git clone -q https://github.com/jtothebell/fake-08.git /tmp/fake08-src
(cd /tmp/fake08-src && git checkout -q $C && git submodule update -q --init libs/z8lua)
mkdir fake08 && cp -r /tmp/fake08-src/source /tmp/fake08-src/libs /tmp/fake08-src/LICENSE.MD /tmp/fake08-src/README.md fake08/
rm -rf fake08/libs/z8lua/.git && echo $C > fake08/UPSTREAM_COMMIT
python3 tools/patch_fake08.py fake08
