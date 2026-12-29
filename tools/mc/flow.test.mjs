import fs from "fs"; import vm from "vm"; import assert from "assert";
const c = { Math, Float32Array }; vm.createContext(c); vm.runInContext(fs.readFileSync(new URL("flow.js", import.meta.url), "utf8") + ";Object.assign(globalThis,{lineWarp,mapTo,mapFrom,stretch,fromTaps})", c);
for (const bpm of [55, 66, 70, 84, 97, 122, 140, 175]) for (const words of [[.05, .3, .55, .8, 1.2, 1.6], [.02, .2, .4, .9], [0, .5], [.1], [0, .15, .4, .7, 1, 1.3, 1.8, 2.4, 2.9]]) {
  const beat = 60 / bpm, d = words.at(-1) + .4, p = c.lineWarp(words, d, beat);
  for (let i = 1; i < p.length; i++) { assert(p[i][0] > p[i - 1][0] && p[i][1] > p[i - 1][1], JSON.stringify([bpm, p])); const r = (p[i][1] - p[i - 1][1]) / (p[i][0] - p[i - 1][0]); assert(r > .65 && r < 1.5, bpm + " " + r); }
  assert(Math.abs(c.mapTo(p, words[0])) < 1e-9);
  const e = c.mapTo(p, words.at(-1)) / (beat / 2); if (words.length > 1 && Math.abs(e - Math.round(e)) > .01) console.log("off grid", bpm, words.length, e.toFixed(2));
}
// clicks at the word starts must come out at the mapped times, and a tone must keep its pitch
const sr = 24000, words = [.1, .42, .8, 1.15, 1.7], d = 2.1, x = new Float32Array(sr * d);
for (let i = 0; i < x.length; i++) x[i] = .3 * Math.sin(2 * Math.PI * 110 * i / sr);
const p = c.lineWarp(words, d, 60 / 84), t0 = Date.now(), y = c.stretch(x, sr, p); let z = 0; for (let i = 1; i < y.length; i++) if (y[i - 1] < 0 && y[i] >= 0) z++;
console.log("pitch in 110, out", (z / (y.length / sr)).toFixed(1), "ms", Date.now() - t0); assert(Math.abs(z / (y.length / sr) - 110) < 3);
const b = new Float32Array(sr * d); for (const w of words) for (let i = 0; i < 1200; i++) b[Math.round(w * sr) + i] = Math.sin(i * .3) * Math.exp(-i / 300);
const q = c.stretch(b, sr, p); for (const w of words) { const m = Math.round(c.mapTo(p, w) * sr); let at = 0, mx = 0; for (let i = Math.max(0, m - 1500); i < m + 1500; i++) if (Math.abs(q[i]) > mx) { mx = Math.abs(q[i]); at = i; } console.log("word lands", ((at - m) / sr * 1000).toFixed(1), "ms"); assert(Math.abs(at - m) < sr * .02); }
const taps = [1000, 1615, 2245, 2850].map((v, i) => v + [3, -5, 6, -4][i]), r = c.fromTaps(taps, [97, 100]); console.log(r); assert.equal(r.bpm, 97); assert(Math.abs(r.one - 1000) < 15);
console.log("ok");
