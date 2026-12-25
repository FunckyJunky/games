// glo_id3.js: the names inside an MP3 file (its ID3v2 tag). Makes a new tag with another title, artist and description, and keeps everything else that is in it: cover, album, year, lyrics.
// The sound itself is never touched: a song goes out as the new tag plus the old file from `skip` on (src/glo_music.js sendSong).
const td = (e, b) => new TextDecoder(e).decode(b), big = (b, i, n) => { let v = 0; for (let j = 0; j < n; j++) v = v * 256 + b[i + j]; return v; }, sync = (b, i) => ((b[i] & 127) << 21) | ((b[i + 1] & 127) << 14) | ((b[i + 2] & 127) << 7) | (b[i + 3] & 127);
const put = (v, n) => Array.from({ length: n }, (_, i) => Math.floor(v / 256 ** (n - 1 - i)) & 255), putSync = (v) => [(v >> 21) & 127, (v >> 14) & 127, (v >> 7) & 127, v & 127];
const loose = (b) => { const o = new Uint8Array(b.length); let n = 0; for (let i = 0; i < b.length; i++) { o[n++] = b[i]; if (b[i] === 255 && b[i + 1] === 0) i++; } return o.subarray(0, n); };
/** how long the tag at the start of a file is, from its first ten bytes. 0: there is none */
export const tagSize = (h) => (h.length >= 10 && h[0] === 73 && h[1] === 68 && h[2] === 51 && h[3] >= 2 && h[3] <= 4 && !((h[6] | h[7] | h[8] | h[9]) & 128) ? 10 + sync(h, 6) + (h[3] === 4 && h[5] & 16 ? 10 : 0) : 0);
const text = (b) => { if (!b.length) return ""; const e = b[0], x = b.subarray(1); let s = e === 1 ? (x[0] === 254 && x[1] === 255 ? td("utf-16be", x.subarray(2)) : td("utf-16le", x[0] === 255 && x[1] === 254 ? x.subarray(2) : x)) : td(e === 2 ? "utf-16be" : e === 3 ? "utf-8" : "windows-1252", x); return s.split("\0")[0]; };
/** {v, frames: [{id, f: flags, b: bytes}]} */
export function readTag(b) {
  if (!tagSize(b)) return { v: 3, frames: [] }; const v = b[3], F = b[5], h = v === 2 ? 6 : 10; let d = b.subarray(10, Math.min(b.length, 10 + sync(b, 6))); if (v === 2 && F & 64) throw new Error("a packed tag");
  if (F & 128 && v < 4) d = loose(d); let at = v > 2 && F & 64 ? (v === 4 ? sync(d, 0) : 4 + big(d, 0, 4)) : 0;
  const ok = (i) => i >= d.length || d[i] === 0 || /^[A-Z][A-Z0-9 ]{2,3}$/.test(td("latin1", d.subarray(i, i + (v === 2 ? 3 : 4)))), frames = [];
  while (at + h <= d.length && d[at] && ok(at)) { let n = v === 2 ? big(d, at + 3, 3) : v === 3 ? big(d, at + 4, 4) : sync(d, at + 4); if (v === 4 && n > 127) { const p = big(d, at + 4, 4); if (!ok(at + h + n) && at + h + p <= d.length && ok(at + h + p)) n = p; }   // some programs write the size the old way
    if (at + h + n > d.length) throw new Error("a broken tag"); const f = v === 2 ? [0, 0] : [d[at + 8], d[at + 9]]; if (v === 4 && F & 128) f[1] |= 2; if (n) frames.push({ id: td("latin1", d.subarray(at, at + (v === 2 ? 3 : 4))), f, b: d.subarray(at + h, at + h + n) }); at += h + n; }
  return { v, frames };
}
const ID = { t: ["TT2", "TIT2"], a: ["TP1", "TPE1"], w: ["COM", "COMM"] };
export const namesIn = (T) => { const g = (k) => { const x = T.frames.find((y) => y.id === ID[k][T.v === 2 ? 0 : 1]); if (!x) return ""; if (T.v > 2 && x.f[1]) return null; return text(x.b); }; return { t: g("t"), a: g("a") }; };
/** the whole new tag. w empty: the description that the file has already stays */
export function writeTag(T, { t, a, w }) {
  const old = T.v === 2, id = (k) => ID[k][old ? 0 : 1], u16 = (s) => { const o = [255, 254]; for (let i = 0; i < s.length; i++) { const c = s.charCodeAt(i); o.push(c & 255, c >> 8); } return o; }, say = (k, s) => ({ id: id(k), f: [0, 0], b: Uint8Array.from([1, ...u16(s), 0, 0]) });
  const mine = (x) => { if (x.id === id("t") || x.id === id("a")) return true; if (!w || x.id !== id("w") || (!old && x.f[1])) return false; const e = x.b[0], s = x.b.subarray(4); return e === 1 || e === 2 ? !(s[0] >= 254 ? s[2] || s[3] : s[0] || s[1]) : !s[0]; };   // only the comment without a name of its own
  const L = [...(t ? [say("t", t)] : []), ...(a ? [say("a", a)] : []), ...(w ? [{ id: id("w"), f: [0, 0], b: Uint8Array.from([1, 101, 110, 103, 255, 254, 0, 0, ...u16(w), 0, 0]) }] : []), ...T.frames.filter((x) => !mine(x))];
  const n = L.reduce((s, x) => s + x.b.length + (old ? 6 : 10), 0), o = new Uint8Array(10 + n); o.set([73, 68, 51, T.v, 0, 0, ...putSync(n)]); let at = 10;
  for (const x of L) { o.set(new TextEncoder().encode(x.id), at); o.set(old ? put(x.b.length, 3) : [...(T.v === 4 ? putSync(x.b.length) : put(x.b.length, 4)), ...x.f], at + (old ? 3 : 4)); at += old ? 6 : 10; o.set(x.b, at); at += x.b.length; }
  return o;
}
