// node src/micro_ear.test.mjs
import fs from "node:fs";
import vm from "node:vm";
import { wav, loudness, howLoud } from "./micro_ear.js";
let bad = 0;
const T = (n, c, x) => { console.log(c ? "ok  " : "FAIL", n, c ? "" : JSON.stringify(x)); if (!c) bad++; };
const ul = (v) => { const s = v < 0 ? 0x80 : 0; v = Math.min(Math.abs(v), 32635) + 132; let e = 7; for (let m = 0x4000; e > 0 && !(v & m); m >>= 1) e--; return ~(s | e << 4 | ((v >> (e + 3)) & 15)) & 255; };   // as in mic.cpp
const piece = (seq, lv, f) => { const b = new ArrayBuffer(4008), d = new DataView(b), u = new Uint8Array(b); d.setUint32(0, 0x4f434f41); d.setUint16(4, seq, true); d.setUint16(6, lv, true); for (let i = 0; i < 4000; i++) u[8 + i] = ul(f(i)); return b; };
const tone = (i) => Math.round(12000 * Math.sin(i * 2 * Math.PI * 440 / 16000)), ps = [piece(0, 700, tone), piece(1, 40, () => 0)], w = new DataView(wav(ps));
T("length", w.byteLength === 44 + 16000 && w.getUint32(40, true) === 16000);
let worst = 0; for (let i = 0; i < 4000; i++) worst = Math.max(worst, Math.abs(w.getInt16(44 + i * 2, true) - tone(i)));
T("the tone comes back", worst < 600, worst);
T("silence stays silent", w.getInt16(44 + 9000, true) === 0);
const box = { window: {}, DataView, ArrayBuffer, Uint8Array, Float32Array }; vm.runInNewContext(fs.readFileSync("public/micro.oco/ear.js", "utf8"), box);
const p = box.window.OcoEar.pcm(ps[0]); T("same as the page's ear.js", [...p].every((v, i) => Math.abs(v * 32768 - w.getInt16(44 + i * 2, true)) < 1.01));
T("loudness", loudness(ps[0]) === 700);
T("words", howLoud([10, 20, 15, 12]).startsWith("almost silent.") && howLoud(Array(16).fill(900)).startsWith("clear sound, steady") && howLoud([10, 10, 4000, 5000, 10, 10, 10, 10]).startsWith("loud."), howLoud([10, 10, 4000, 5000]));
process.exit(bad ? 1 : 0);
