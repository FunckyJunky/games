#!/bin/bash
# build.sh: tools/drone -> public/other/drone. Needs node; bake/ only when her drawing in tools/erroroffline/app.c changed.
set -e; cd "$(dirname "$0")"; O=../../public/other/drone; mkdir -p $O; [ -d node_modules/earcut ] || npm i --no-save earcut@3 esbuild @mapbox/vector-tile pbf >/dev/null
V=$(cat src/* atlas.png harmen.png foot.png him.png leeg.png | sha1sum | cut -c1-8); cat src/head.js src/picture.js.txt src/ground.js src/flight.js > src/main.gen.js
npx esbuild src/main.gen.js --bundle --minify --format=esm --target=es2021 --outfile=$O/main.js --log-level=warning; npx esbuild src/worker.js --bundle --minify --format=esm --target=es2021 --outfile=$O/worker.js --log-level=warning
sed "s/@V@/$V/g" src/page.html > $O/index.html; sed -i "s/@V@/$V/g" $O/main.js; cp atlas.png harmen.png foot.png him.png leeg.png icon-180.png icon-192.png icon-512.png $O/; rm src/main.gen.js
printf '%s' '{"name":"Glovia drone","short_name":"Glovia drone","description":"Glovia vliegt met je mee boven de echte wereld","lang":"nl","start_url":"/other/drone/","scope":"/other/drone/","display":"standalone","orientation":"portrait","background_color":"#1b1f3f","theme_color":"#14101f","icons":[{"src":"icon-192.png","sizes":"192x192","type":"image/png"},{"src":"icon-512.png","sizes":"512x512","type":"image/png"}]}' > $O/manifest.webmanifest; ls -la $O
