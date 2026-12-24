// Mistwalkers build: game.js (readable) -> out/index.html (error.blue) and out/game.html (artifact)
import { transformSync } from 'esbuild';
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
const dir = new URL('.', import.meta.url).pathname;
const src = readFileSync(dir + 'game.js', 'utf8');
const js = transformSync(src, { minify: true, target: 'es2020', legalComments: 'none' }).code.replace(/<\/script/gi, '<\\/script');
const head = readFileSync(dir + 'shell_head.html', 'utf8'), tail = readFileSync(dir + 'shell_tail.html', 'utf8');
mkdirSync(dir + 'out', { recursive: true });
const eb = '<script src="/lib/gamelab.js"></script>\n<script>window.BG_BASE = "/games/mistwalkers/audio/";</script>\n';
writeFileSync(dir + 'out/index.html', head + eb + '<script>' + js + '</script>' + tail);
writeFileSync(dir + 'out/game.html', head + '<script>' + js + '</script>' + tail);
console.log('game.html', Math.round((head.length + js.length + tail.length) / 1024) + ' KB');
