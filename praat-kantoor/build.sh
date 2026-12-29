# needs three@0.188 and esbuild in node_modules somewhere above this folder, or NODE_PATH
cd "$(dirname "$0")" && O=../public/other/praat/kantoor && mkdir -p $O && ${ESBUILD:-npx esbuild} kantoor.js --bundle --minify --format=esm --target=es2022 --legal-comments=eof --outfile=$O/kantoor.js && cp sec.bin $O/kantoor.bin && cp sec.json $O/model.json && cp kit/LICENSE $O/LICENSE-kit.txt && ls -la $O
