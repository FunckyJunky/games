# Mistwalkers source

`game.js` is the whole game (the World Tester engine, three.js r170 and the Mistwalkers layer) as one
readable file. It was recovered from the deployed build on 2026-12-24 after the original module
folder was lost, so names inside are short; the shaders and settings text are as written.

Build: `npm i` once, then `node build.mjs`. It writes
- `out/index.html`: the error.blue copy (loads `/lib/gamelab.js`, sets `window.BG_BASE` for the
  recorded sound); copy it to `public/games/mistwalkers/index.html`
- `out/game.html`: the Claude artifact copy (no gamelab, no recorded sound)

`shell_head.html` and `shell_tail.html` are the page around the script (styles, HUD markup).
