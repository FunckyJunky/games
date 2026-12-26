// opk.js: reads the files out of a FunKey app. An OPK is a squashfs 4.0 picture with zlib blocks; DecompressionStream does the unpacking.
const inflate = async (u) => new Uint8Array(await new Response(new Blob([u]).stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer());
export async function openOpk(buf) {
  const v = new DataView(buf), B = new Uint8Array(buf), u16 = (d, o) => d.getUint16(o, true), u32 = (d, o) => d.getUint32(o, true), u64 = (d, o) => Number(d.getBigUint64(o, true)), dv = (u) => new DataView(u.buffer, u.byteOffset, u.byteLength);
  if (u32(v, 0) !== 0x73717368) throw new Error("geen opk"); const bs = u32(v, 12), nfrag = u32(v, 16), zip = u16(v, 20), root = u64(v, 32), iT = u64(v, 64), dT = u64(v, 72), fT = u64(v, 80); if (zip !== 1) throw new Error("opk zip");
  // tables are rows of small packed blocks; `at` remembers where each begins
  const meta = async (from, to) => { const L = [], at = new Map(); let p = from, n = 0; while (p < to) { const h = u16(v, p), z = h & 0x7fff, raw = h & 0x8000, d = B.subarray(p + 2, p + 2 + z); at.set(p - from, n); const o = raw ? d : await inflate(d); L.push(o); n += o.length; p += 2 + z; } const o = new Uint8Array(n); let q = 0; for (const x of L) { o.set(x, q); q += x.length; } return { d: dv(o), u: o, at }; };
  const nb = Math.ceil(nfrag / 512), first = nfrag ? u64(v, fT) : fT, I = await meta(iT, dT), D = await meta(dT, first), frags = [];
  if (nfrag) for (let i = 0; i < nb; i++) { const p = u64(v, fT + i * 8), h = u16(v, p), z = h & 0x7fff, d = B.subarray(p + 2, p + 2 + z), o = dv(h & 0x8000 ? d : await inflate(d)); for (let q = 0; q + 16 <= o.byteLength; q += 16) frags.push({ s: u64(o, q), z: u32(o, q + 8) }); }
  const ino = (blk, off) => I.at.get(blk) + off, r = ino(Math.floor(root / 65536), root % 65536), t = u16(I.d, r); if (t !== 1 && t !== 8) throw new Error("opk map");
  const size = t === 1 ? u16(I.d, r + 24) : u32(I.d, r + 20), db = t === 1 ? u32(I.d, r + 16) : u32(I.d, r + 24), dof = t === 1 ? u16(I.d, r + 26) : u16(I.d, r + 34), F = new Map();
  let p = D.at.get(db) + dof; const end = p + size - 3;
  while (p < end) { const n = u32(D.d, p) + 1, st = u32(D.d, p + 4); p += 12; for (let i = 0; i < n; i++) { const off = u16(D.d, p), ty = u16(D.d, p + 4), ln = u16(D.d, p + 6) + 1, name = new TextDecoder().decode(D.u.subarray(p + 8, p + 8 + ln)); p += 8 + ln; if (ty === 2 || ty === 9) F.set(name, ino(st, off)); } }
  const fcache = new Map(), block = async (s, z) => { const raw = z & 0x1000000, n = z & 0xffffff, d = B.subarray(s, s + n); return raw ? d : inflate(d); };
  return { names: [...F.keys()], async read(name) {
    const q = F.get(name); if (q === undefined) return null; const ty = u16(I.d, q), big = ty === 9; let s = big ? u64(I.d, q + 16) : u32(I.d, q + 16); const fr = big ? u32(I.d, q + 44) : u32(I.d, q + 20), fo = big ? u32(I.d, q + 48) : u32(I.d, q + 24), len = big ? u64(I.d, q + 24) : u32(I.d, q + 28), ls = q + (big ? 56 : 32), nbk = fr === 0xffffffff ? Math.ceil(len / bs) : Math.floor(len / bs), o = new Uint8Array(len); let w = 0;
    for (let i = 0; i < nbk; i++) { const z = u32(I.d, ls + i * 4); if (z & 0xffffff) { o.set(await block(s, z), w); s += z & 0xffffff; } w += bs; }
    if (fr !== 0xffffffff) { if (!fcache.has(fr)) fcache.set(fr, block(frags[fr].s, frags[fr].z)); const f = await fcache.get(fr); o.set(f.subarray(fo, fo + (len - w)), w); } return o; } };
}
