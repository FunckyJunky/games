#!/bin/bash
cd "$(dirname "$0")"; npx esbuild src/main.js --bundle --minify --format=esm --outfile=dist/app.js
