// micro_ear.js: what the camera's microphone sends (see micro.js, "OCOA"), as a WAV for speech to text and as plain words
// about how loud it was. Used by Claude's listen tool.
export const RATE = 16000;
export const loudness = (piece) => new DataView(piece).getUint16(6, true);
export function wav(pieces) {
  const n = pieces.reduce((s, p) => s + p.byteLength - 8, 0), buf = new ArrayBuffer(44 + n * 2), d = new DataView(buf);
  const t = (o, s) => [...s].forEach((c, i) => d.setUint8(o + i, c.charCodeAt(0)));
  t(0, "RIFF"); d.setUint32(4, 36 + n * 2, true); t(8, "WAVEfmt "); d.setUint32(16, 16, true); d.setUint16(20, 1, true); d.setUint16(22, 1, true);
  d.setUint32(24, RATE, true); d.setUint32(28, RATE * 2, true); d.setUint16(32, 2, true); d.setUint16(34, 16, true); t(36, "data"); d.setUint32(40, n * 2, true);
  let o = 44;
  for (const p of pieces) for (const b of new Uint8Array(p, 8)) {
    const u = ~b & 255, v = (((u & 15) << 3) + 132 << (u >> 4 & 7)) - 132;
    d.setInt16(o, u & 128 ? -v : v, true); o += 2;
  }
  return buf;
}
// the same steps as Glovia's (public/other/glovia/app.js, ear())
const step = (v) => (v > 3000 ? "loud" : v > 500 ? "clear sound" : v > 120 ? "soft sound" : "almost silent");
export function howLoud(levels) {
  const l = [...levels].sort((a, b) => a - b), mid = l[l.length >> 1] || 0, top = l.at(-2) ?? l.at(-1) ?? 0, sec = [];
  for (let i = 0; i < levels.length; i += 4) sec.push(Math.max(...levels.slice(i, i + 4)));
  return step(top) + (mid > top * .6 && top > 120 ? ", steady the whole time" : "") + ". Second by second (0 to 65535, before evening out): " + sec.join(", ");
}
