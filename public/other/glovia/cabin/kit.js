// kit.js: small tools. Everything that stands still is put together per material, so that a phone draws the whole cabin in a few strokes.
import * as T from 'three';
import { mergeGeometries } from './BufferGeometryUtils.js';
export let sd = 7; export const seed = n => sd = n;
export const R = () => { sd = sd + 0x6d2b79f5 | 0; let t = Math.imul(sd ^ sd >>> 15, 1 | sd); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
export const mix = (a, b, t) => a + (b - a) * t, cl = v => v < 0 ? 0 : v > 1 ? 1 : v, ss = (a, b, v) => { v = cl((v - a) / (b - a)); return v * v * (3 - 2 * v); }, V = (x = 0, y = 0, z = 0) => new T.Vector3(x, y, z);
export class Batch {
  constructor(parent, cast = true) { this.p = parent; this.m = new Map(); this.st = [new T.Matrix4()]; this.cast = cast; }
  at(x, y, z, ry, f, rx = 0, rz = 0) { this.st.push(this.st.at(-1).clone().multiply(new T.Matrix4().compose(V(x, y, z), new T.Quaternion().setFromEuler(new T.Euler(rx, ry, rz, 'YXZ')), V(1, 1, 1)))); f(); this.st.pop(); return this; }
  add(g, mat, x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0, sx = 1, sy = sx, sz = sx) {
    g = g.index ? g.toNonIndexed() : g.clone(); for (const k in g.attributes) if (!['position', 'normal', 'uv'].includes(k)) g.deleteAttribute(k); if (!g.attributes.uv) g.setAttribute('uv', new T.BufferAttribute(new Float32Array(g.attributes.position.count * 2), 2)); g.morphAttributes = {}; g.clearGroups();
    g.applyMatrix4(this.st.at(-1).clone().multiply(new T.Matrix4().compose(V(x, y, z), new T.Quaternion().setFromEuler(new T.Euler(rx, ry, rz)), V(sx, sy, sz)))); (this.m.get(mat) || this.m.set(mat, []).get(mat)).push(g); return this;
  }
  flush() { const out = []; for (const [mat, l] of this.m) { const o = new T.Mesh(mergeGeometries(l), mat); o.castShadow = this.cast && !mat.userData.noCast; o.receiveShadow = true; this.p.add(o); out.push(o); } this.m.clear(); return out; }
}
/** phones: smaller pictures, so that the cabin fits in their memory */
export const LOW = matchMedia('(pointer:coarse)').matches;
export const canvas = (w, h, f, o = {}) => { const c = document.createElement('canvas'); c.width = w; c.height = h; f(c.getContext('2d'), w, h); const t = new T.CanvasTexture(c); if (!o.data) t.colorSpace = T.SRGBColorSpace; t.wrapS = t.wrapT = T.RepeatWrapping; t.anisotropy = 8; return t; };
/** grain along x, plank edges and nails: colour and relief for a floor of boards */
export function boards({ cols, n = 1024, rows = 7, len = 3, sdv = 5 }) {
  seed(sdv); const P = []; for (let j = 0; j < rows; j++) { const off = R(); const q = []; for (let i = 0; i < len; i++) q.push([cols[R() * cols.length | 0], .84 + R() * .3, R() * 900]); P.push([off, q]); }
  const draw = (g, w, h, bump) => { const H = h / rows, L = w / len; for (let j = 0; j < rows; j++) for (let i = -1; i <= len; i++) { const [off, q] = P[j], [c, l, s] = q[(i + len) % len], x = (i + off) * L, y = j * H; g.save(); g.beginPath(); g.rect(x, y, L, H); g.clip(); const k = new T.Color(c).multiplyScalar(bump ? 1 : l); g.fillStyle = bump ? '#9a9a9a' : '#' + k.getHexString(); g.fillRect(x, y, L, H);
      sd = s * 77 | 0; for (let a = 0; a < 46; a++) { const yy = y + R() * H, amp = 2 + R() * 5, ph = R() * 6; g.strokeStyle = bump ? `rgba(40,40,40,${.12 + R() * .2})` : `rgba(${R() < .75 ? '40,20,8' : '255,205,140'},${.05 + R() * .13})`; g.lineWidth = .6 + R() * 2; g.beginPath(); for (let t = 0; t <= L; t += 16) g.lineTo(x + t, yy + Math.sin(t / 90 + ph) * amp + Math.sin(t / 33 + ph * 2) * 1.2); g.stroke(); }
      if (R() < .7) { const kx = x + R() * L, ky = y + H * (.3 + R() * .4); for (let a = 7; a > 0; a--) { g.strokeStyle = bump ? `rgba(20,20,20,.25)` : `rgba(45,22,8,${.1 + .05 * (7 - a)})`; g.lineWidth = 2; g.beginPath(); g.ellipse(kx, ky, a * 3.4, a * 1.7, 0, 0, 7); g.stroke(); } }
      g.fillStyle = bump ? '#111' : 'rgba(18,8,3,.8)'; g.fillRect(x, y, L, 3.4); g.fillRect(x, y, 3.4, H); g.fillStyle = bump ? '#222' : 'rgba(25,14,8,.85)'; for (const a of [.22, .78]) for (const b of [14, L - 12]) { g.beginPath(); g.arc(x + b, y + H * a, 3.2, 0, 7); g.fill(); } g.restore(); } };
  return { map: canvas(n, n, (g, w, h) => draw(g, w, h, 0)), bumpMap: canvas(n, n, (g, w, h) => draw(g, w, h, 1), { data: 1 }), bumpScale: 2.2 };
}
