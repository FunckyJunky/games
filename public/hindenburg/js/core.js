// LZ 129 "Hindenburg": shared pieces. Units are metres. x = station along the ship (the "ring number": metres
// from the tail datum), y = up from the ship's axis, z = starboard. Port is -z. The nose is at x = 247.
import * as THREE from 'three';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';
export { THREE };

export const TAIL = 2, NOSE = 247, RMAX = 20.6, Y0 = 22.9, D2R = Math.PI / 180;
export const RINGS = [20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 233]; // the 15 main rings
export const DECK = { x0: 173, x1: 188, A: -16.1, Atop: -13.72, B: -18.5, Btop: -16.22, cab: 5.37, rail: 9.4, Bz: 4.6 };
export const CAR = { x0: 199.6, x1: 209.4, floor: -20.05, half: 1.6 };

/* ---------- hull radius, monotone cubic through the lines of the ship ---------- */
const HX = [2, 4, 10, 20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 226, 233, 239, 243, 245.5, 247];
const HR = [0, .07, .17, .325, .52, .69, .82, .905, .957, .987, 1, 1, .99, .967, .932, .863, .725, .61, .475, .33, .205, .11, 0];
const HM = (() => {
  const n = HX.length, d = [], m = [];
  for (let i = 0; i < n - 1; i++) d[i] = (HR[i + 1] - HR[i]) / (HX[i + 1] - HX[i]);
  m[0] = d[0]; m[n - 1] = d[n - 2];
  for (let i = 1; i < n - 1; i++) m[i] = d[i - 1] * d[i] <= 0 ? 0 : 2 * d[i - 1] * d[i] / (d[i - 1] + d[i]);
  return m;
})();
export function R(x) {
  if (x <= TAIL || x >= NOSE) return 0;
  let i = 0; while (x > HX[i + 1]) i++;
  const h = HX[i + 1] - HX[i], t = (x - HX[i]) / h, t2 = t * t, t3 = t2 * t;
  return RMAX * ((2 * t3 - 3 * t2 + 1) * HR[i] + (t3 - 2 * t2 + t) * h * HM[i] + (3 * t2 - 2 * t3) * HR[i + 1] + (t3 - t2) * h * HM[i + 1]);
}
// 36-sided: corner k sits 5 + 10k degrees from the bottom, counted towards starboard
// height of the drawn (flat-sided) skin of the belly at x, z
export const skinY = (x, z) => { z = Math.abs(z); for (let k = 0; k < 9; k++) { const a = corner(x, k - 1), b = corner(x, k); if (z <= b.z) return a.y + (b.y - a.y) * (z - a.z) / (b.z - a.z); } return 0; };
// openings cut through a material, world boxes [x0, x1, y0, y1, half width in z]
export const HOLES = [];
export const cutBox = (names, h) => { HOLES.push([names, ...h]); for (const nm of names) { if (!M[nm].userData.wear) wearOn(M[nm], .3, .7, 1); const m = M[nm], base = m.onBeforeCompile, key = m.customProgramCacheKey(), f = v => v.toFixed(3); m.onBeforeCompile = (sh, r) => { base(sh, r); sh.fragmentShader = sh.fragmentShader.replace('#include <map_fragment>', `if(vWp.x>${f(h[0])}&&vWp.x<${f(h[1])}&&vWp.y>${f(h[2])}&&vWp.y<${f(h[3])}&&abs(vWp.z-(${f(h[5] || 0)}))<${f(h[4])})discard;\n#include <map_fragment>`); }; m.customProgramCacheKey = () => key + 'cut' + h.map(f).join(); } };
export const corner = (x, k, off = 0) => { const a = (5 + 10 * k) * D2R, r = R(x) + off; return new THREE.Vector3(x, -Math.cos(a) * r, Math.sin(a) * r); };
export const onHull = (x, deg, off = 0) => { const a = deg * D2R, k = Math.floor((deg - 5) / 10), m = (10 + 10 * k) * D2R, r = R(x) * Math.cos(5 * D2R) / Math.cos(a - m) + off; return new THREE.Vector3(x, -Math.cos(a) * r, Math.sin(a) * r); };
// half width of the hull at height y
export function hw(x, y) {
  const r = R(x); let lo = 0, hi = 90;
  if (y < -r * Math.cos(5 * D2R)) return 0;
  for (let i = 0; i < 22; i++) { const m = (lo + hi) / 2; onHull(x, m).y < y ? lo = m : hi = m; }
  return onHull(x, lo).z;
}
export const keelY = x => { // the keel walkway
  const base = -R(x) * .9962 + 1.05;
  const f = (a, b, t) => { t = Math.min(1, Math.max(0, (t - a) / (b - a))); return t * t * (3 - 2 * t); };
  const w = f(168.5, 172.8, x) * (1 - f(188.2, 192, x));
  return base * (1 - w) + DECK.B * w;
};

/* ---------- canvas textures ---------- */
let seed = 7; export const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
export const canvas = (w, h, f) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const g = c.getContext('2d'); f(g, w, h); return c; };
export function tex(w, h, f, o = {}) {
  const t = new THREE.CanvasTexture(canvas(w, h, f));
  if (o.color !== false) t.colorSpace = THREE.SRGBColorSpace;
  if (o.repeat !== false) t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.anisotropy = o.aniso || 8; return t;
}
const noise = (g, w, h, n, a, dark = '0,0,0', light = '255,255,255', s = 3) => { for (let i = 0; i < n; i++) { g.fillStyle = `rgba(${rnd() < .5 ? dark : light},${rnd() * a})`; g.fillRect(rnd() * w, rnd() * h, rnd() * s + .5, rnd() * s + .5); } };

export const T = {};
export function makeTextures() {
  // doped cotton: one facet wide, 5 m long (lacing strips, stitching, brush marks of the aluminium dope)
  T.skin = tex(512, 512, (g, w, h) => {
    g.fillStyle = '#c3c6c4'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 260; i++) { g.fillStyle = `rgba(${rnd() < .5 ? '255,255,255' : '90,96,100'},${rnd() * .022})`; const x = rnd() * w, bw = 4 + rnd() * 40; g.fillRect(x, 0, bw, h); }
    for (let i = 0; i < 60; i++) { g.fillStyle = `rgba(80,86,90,${rnd() * .018})`; g.fillRect(0, rnd() * h, w, 2 + rnd() * 26); }
    noise(g, w, h, 2600, .07);
    g.fillStyle = 'rgba(235,238,236,.5)'; g.fillRect(0, 0, w, 15); g.fillRect(0, 0, 13, h); g.fillRect(w - 13, 0, 13, h);
    g.fillStyle = 'rgba(60,66,72,.42)'; g.fillRect(0, 15, w, 2.5); g.fillRect(13, 0, 2.5, h); g.fillRect(w - 15, 0, 2.5, h); g.fillRect(0, 0, w, 1.5);
    g.fillStyle = 'rgba(70,76,82,.35)'; for (let y = 4; y < h; y += 11) { g.fillRect(5, y, 3, 5); g.fillRect(w - 8, y, 3, 5); }
    for (let x = 4; x < w; x += 11) g.fillRect(x, 6, 5, 3);
  });
  T.skinB = tex(256, 256, (g, w, h) => {
    const im = g.createImageData(w, h);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const u = x / w, v = y / h; const p = 190 - 95 * Math.pow(Math.sin(Math.PI * u), .8) * Math.pow(Math.sin(Math.PI * v), .5) + (rnd() - .5) * 7 + (u < .03 || u > .97 || v < .03 ? 22 : 0); const i = (y * w + x) * 4; im.data[i] = im.data[i + 1] = im.data[i + 2] = p; im.data[i + 3] = 255; }
    g.putImageData(im, 0, 0);
  }, { color: false });
  // lattice girder: alpha cut-outs, one tile per 0.5 m
  T.lattice = tex(128, 128, (g, w, h) => {
    g.clearRect(0, 0, w, h); g.strokeStyle = g.fillStyle = '#fff';
    g.fillRect(0, 0, 22, h); g.fillRect(w - 22, 0, 22, h);
    g.lineWidth = 15; g.beginPath(); g.moveTo(8, 0); g.lineTo(w - 8, h / 2); g.lineTo(8, h); g.stroke(); g.beginPath(); g.moveTo(w - 8, 0); g.lineTo(8, h / 2); g.lineTo(w - 8, h); g.stroke();
    g.globalCompositeOperation = 'source-atop'; g.fillStyle = 'rgba(0,0,0,.28)'; for (let y = 8; y < h; y += 16) { g.beginPath(); g.arc(11, y, 3, 0, 7); g.arc(w - 11, y, 3, 0, 7); g.fill(); }
  });
  T.holes = tex(64, 64, (g, w, h) => { g.fillStyle = '#fff'; g.fillRect(0, 0, w, h); g.globalCompositeOperation = 'destination-out'; g.beginPath(); g.arc(32, 32, 17, 0, 7); g.fill(); });
  T.cell = tex(512, 512, (g, w, h) => {
    g.fillStyle = '#d9cfb4'; g.fillRect(0, 0, w, h); noise(g, w, h, 3000, .06, '120,95,50');
    for (let i = 0; i < 26; i++) { g.strokeStyle = `rgba(120,100,60,${.05 + rnd() * .09})`; g.lineWidth = 2 + rnd() * 9; g.beginPath(); const x = rnd() * w; g.moveTo(x, 0); g.bezierCurveTo(x + rnd() * 90 - 45, h * .3, x + rnd() * 90 - 45, h * .7, x, h); g.stroke(); }
    g.strokeStyle = 'rgba(70,60,45,.55)'; g.lineWidth = 1.6; for (let i = -8; i <= 16; i++) { g.beginPath(); g.moveTo(i * 64, 0); g.lineTo(i * 64 + 512, h); g.moveTo(i * 64, 0); g.lineTo(i * 64 - 512, h); g.stroke(); }
  });
  T.concrete = tex(1024, 1024, (g, w, h) => {
    g.fillStyle = '#7b7972'; g.fillRect(0, 0, w, h); noise(g, w, h, 26000, .1, '40,38,34', '220,216,205', 3);
    for (let i = 0; i < 34; i++) { const x = rnd() * w, y = rnd() * h, r = 20 + rnd() * 90, a = g.createRadialGradient(x, y, 0, x, y, r); a.addColorStop(0, `rgba(45,40,34,${.06 + rnd() * .16})`); a.addColorStop(1, 'rgba(45,40,34,0)'); g.fillStyle = a; g.fillRect(x - r, y - r, 2 * r, 2 * r); }
    g.strokeStyle = 'rgba(40,38,34,.55)'; g.lineWidth = 3; for (let i = 0; i <= 2; i++) { g.beginPath(); g.moveTo(i * 512, 0); g.lineTo(i * 512, h); g.moveTo(0, i * 512); g.lineTo(w, i * 512); g.stroke(); }
    g.strokeStyle = 'rgba(40,38,34,.3)'; g.lineWidth = 1; for (let i = 0; i < 9; i++) { let x = rnd() * w, y = rnd() * h; g.beginPath(); g.moveTo(x, y); for (let k = 0; k < 14; k++) g.lineTo(x += rnd() * 40 - 20, y += rnd() * 30); g.stroke(); }
  });
  T.sheet = tex(512, 512, (g, w, h) => {
    for (let x = 0; x < w; x += 16) { const a = g.createLinearGradient(x, 0, x + 16, 0); a.addColorStop(0, '#7d8481'); a.addColorStop(.5, '#a9afab'); a.addColorStop(1, '#6f7673'); g.fillStyle = a; g.fillRect(x, 0, 16, h); }
    for (let i = 0; i < 70; i++) { g.fillStyle = `rgba(92,66,40,${rnd() * .12})`; g.fillRect(rnd() * w, rnd() * h, 2 + rnd() * 7, 40 + rnd() * 240); }
    g.fillStyle = 'rgba(30,34,34,.5)'; g.fillRect(0, 0, w, 3); g.fillRect(0, 256, w, 3);
  });
  T.wood = tex(512, 512, (g, w, h) => {
    g.fillStyle = '#6a4024'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 420; i++) { g.strokeStyle = `rgba(${rnd() < .5 ? '40,20,8' : '150,96,54'},${rnd() * .2})`; g.lineWidth = rnd() * 3; const y = rnd() * h; g.beginPath(); g.moveTo(0, y); g.bezierCurveTo(w * .3, y + rnd() * 16 - 8, w * .6, y + rnd() * 16 - 8, w, y); g.stroke(); }
  });
  T.plank = tex(512, 512, (g, w, h) => { g.fillStyle = '#4c4942'; g.fillRect(0, 0, w, h); for (let i = 0; i < 8; i++) { g.fillStyle = `rgba(${rnd() < .5 ? '20,18,14' : '130,120,104'},${.05 + rnd() * .16})`; g.fillRect(0, i * 64, w, 64); g.fillStyle = 'rgba(10,9,7,.7)'; g.fillRect(0, i * 64, w, 3); } noise(g, w, h, 5000, .14, '20,18,14', '170,160,140', 4); });
  // carpets: the small dotted check of the photographs
  const carpet = (a, b, c) => tex(256, 256, (g, w, h) => { g.fillStyle = a; g.fillRect(0, 0, w, h); for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { g.fillStyle = (x + y) % 2 ? b : c; g.fillRect(x * 16 + 3, y * 16 + 3, 10, 10); } noise(g, w, h, 5000, .16); });
  T.carpet = carpet('#6e2a1c', '#7f3524', '#5f2417'); T.carpetC = carpet('#4a2b23', '#5a372c', '#40241d'); T.lino = carpet('#25303b', '#2b3844', '#212b35');
  // gondola: satin sheet with scratches and stains; a pressed rib with flanged lightening holes, one tile per hole
  T.satin = tex(1024, 1024, (g, w, h) => { g.fillStyle = '#a5a59f'; g.fillRect(0, 0, w, h); for (let i = 0; i < 70; i++) { const x = rnd() * w, y = rnd() * h, r = 60 + rnd() * 240, a = g.createRadialGradient(x, y, 0, x, y, r), c = rnd() < .5 ? '196,196,190' : '92,88,78'; a.addColorStop(0, `rgba(${c},${.05 + rnd() * .12})`); a.addColorStop(1, `rgba(${c},0)`); g.fillStyle = a; g.fillRect(x - r, y - r, 2 * r, 2 * r); } for (let i = 0; i < 2600; i++) { g.strokeStyle = `rgba(${rnd() < .5 ? '255,255,250' : '60,58,52'},${rnd() * .1})`; g.lineWidth = .5 + rnd(); const x = rnd() * w, y = rnd() * h, a = rnd() * 6.3, l = 8 + rnd() * 70; g.beginPath(); g.moveTo(x, y); g.lineTo(x + Math.cos(a) * l * .3, y + Math.sin(a) * l); g.stroke(); } for (let i = 0; i < 30; i++) { g.fillStyle = `rgba(74,60,40,${rnd() * .1})`; g.fillRect(rnd() * w, rnd() * h, 2 + rnd() * 8, 30 + rnd() * 160); } });
  T.rib = tex(256, 256, (g, w, h) => { g.fillStyle = '#a3a39d'; g.fillRect(0, 0, w, h); for (let i = 0; i < 300; i++) { g.fillStyle = `rgba(${rnd() < .5 ? '230,230,224' : '70,66,58'},${rnd() * .12})`; g.fillRect(rnd() * w, rnd() * h, 1 + rnd() * 3, 10 + rnd() * 60); } g.fillStyle = 'rgba(40,38,34,.4)'; g.fillRect(24, 0, 3, h); g.fillRect(w - 27, 0, 3, h); g.fillStyle = 'rgba(255,255,250,.35)'; g.fillRect(27, 0, 2, h); g.fillRect(w - 24, 0, 2, h);
    const a = g.createRadialGradient(128, 128, 62, 128, 128, 88); a.addColorStop(0, '#dcdcd6'); a.addColorStop(.35, '#c3c3bc'); a.addColorStop(.7, '#77766f'); a.addColorStop(1, 'rgba(163,163,157,0)'); g.fillStyle = a; g.beginPath(); g.arc(128, 128, 88, 0, 7); g.fill(); g.strokeStyle = 'rgba(250,250,245,.7)'; g.lineWidth = 3; g.beginPath(); g.arc(128, 128, 78, 3.5, 5.6); g.stroke();
    for (const x of [12, w - 12]) for (const y of [32, 96, 160, 224]) { g.fillStyle = 'rgba(30,28,24,.5)'; g.beginPath(); g.arc(x + 1, y + 2, 7, 0, 7); g.fill(); g.fillStyle = '#c2c2bb'; g.beginPath(); g.arc(x, y, 6, 0, 7); g.fill(); g.fillStyle = 'rgba(255,255,255,.7)'; g.beginPath(); g.arc(x - 2, y - 2, 2, 0, 7); g.fill(); }
    g.globalCompositeOperation = 'destination-out'; g.beginPath(); g.arc(128, 128, 64, 0, 7); g.fill(); });
  T.wainB = null;
  // woven cloths computed thread by thread
  const px = (w, h, f, o) => tex(w, h, g => { const im = g.createImageData(w, h), d = im.data; for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < w; x++, i += 4) { const c = f(x, y); d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255; } g.putImageData(im, 0, 0); }, o);
  { const tx = [...Array(512)].map(() => rnd()), ty = [...Array(512)].map(() => rnd()); T.fabric = px(512, 512, (x, y) => { const o = (x >> 1) + (y >> 1) & 1, s = o ? .5 + .5 * Math.sin(x * 3.1416 / 2 + .8) : .5 + .5 * Math.sin(y * 3.1416 / 2 + .8), k = .9 + .07 * s + .05 * (o ? tx[x >> 1] : ty[y >> 1]) - .03 + (rnd() - .5) * .035; return [228 * k, 218 * k, 189 * k]; });
    T.weave = px(256, 256, (x, y) => { const a = x & 7, c = y & 7, o = (x >> 3) + (y >> 3) & 1, s = o ? Math.sin((a + .5) / 8 * 3.1416) : Math.sin((c + .5) / 8 * 3.1416), k = 178 + 66 * s + (rnd() - .5) * 26 + (o ? tx[x >> 3] : ty[y >> 3]) * 16 - 8; return [k, k, k]; }); }
  // leather grain, linen creases
  T.leather = tex(512, 512, (g, w, h) => { g.fillStyle = '#d2d2d2'; g.fillRect(0, 0, w, h); for (let i = 0; i < 9000; i++) { const x = rnd() * w, y = rnd() * h, q = 3 + rnd() * 5; g.strokeStyle = `rgba(0,0,0,${.12 + rnd() * .22})`; g.fillStyle = `rgba(255,255,255,${rnd() * .22})`; g.lineWidth = .8; g.beginPath(); for (let k = 0; k < 6; k++) { const a = k * 1.047 + rnd() * .5; g.lineTo(x + Math.cos(a) * q, y + Math.sin(a) * q * .8); } g.closePath(); g.fill(); g.stroke(); } for (let i = 0; i < 26; i++) { g.strokeStyle = `rgba(0,0,0,${.1 + rnd() * .2})`; g.lineWidth = 1 + rnd(); g.beginPath(); let x = rnd() * w, y = rnd() * h; g.moveTo(x, y); for (let k = 0; k < 7; k++) g.lineTo(x += rnd() * 26 - 9, y += rnd() * 22 - 11); g.stroke(); } });
  T.linen = tex(512, 512, (g, w, h) => { g.fillStyle = '#f3efe4'; g.fillRect(0, 0, w, h); for (let i = 0; i < 512; i += 2) { g.fillStyle = `rgba(120,110,90,${rnd() * .07})`; g.fillRect(i, 0, 1, h); g.fillRect(0, i, w, 1); } for (let i = 0; i < 22; i++) { const x = rnd() * w, y = rnd() * h, l = 60 + rnd() * 190, a = rnd() * 6.3, q = 7 + rnd() * 16, c = Math.cos(a), n = Math.sin(a), d = g.createLinearGradient(x - n * q, y + c * q, x + n * q, y - c * q); d.addColorStop(0, 'rgba(120,112,96,0)'); d.addColorStop(.48, `rgba(120,112,96,${.12 + rnd() * .12})`); d.addColorStop(.56, 'rgba(255,255,255,.35)'); d.addColorStop(1, 'rgba(255,255,255,0)'); g.fillStyle = d; g.save(); g.translate(x, y); g.rotate(a); g.fillRect(-l / 2, -q, l, 2 * q); g.restore(); } });
  T.rivetB = tex(1024, 1024, (g, w, h) => { g.fillStyle = '#808080'; g.fillRect(0, 0, w, h); for (let i = 0; i < 40; i++) { const x = rnd() * w, y = rnd() * h, q = 70 + rnd() * 160, a = g.createRadialGradient(x, y, 0, x, y, q), c = rnd() < .5 ? '150,150,150' : '104,104,104'; a.addColorStop(0, `rgba(${c},.45)`); a.addColorStop(1, `rgba(${c},0)`); g.fillStyle = a; g.fillRect(x - q, y - q, 2 * q, 2 * q); } g.fillStyle = '#404040'; for (const k of [0, 512]) { g.fillRect(k, 0, 4, h); g.fillRect(0, k, w, 4); } const rv = (x, y) => { const a = g.createRadialGradient(x, y, 0, x, y, 8); a.addColorStop(0, '#fff'); a.addColorStop(.7, '#d8d8d8'); a.addColorStop(1, '#808080'); g.fillStyle = a; g.beginPath(); g.arc(x, y, 8, 0, 7); g.fill(); }; for (const k of [0, 512]) for (let q = 16; q < 1024; q += 32) { rv(k + 18, q); rv(k ? k - 18 : w - 18, q); rv(q, k + 18); } }, { color: false });
  T.pig = tex(512, 512, (g, w, h) => { g.fillStyle = '#c79a4c'; g.fillRect(0, 0, w, h); for (let i = 0; i < 40; i++) { const x = rnd() * w, y = rnd() * h, r = 40 + rnd() * 120, a = g.createRadialGradient(x, y, 0, x, y, r); a.addColorStop(0, `rgba(${rnd() < .5 ? '110,66,20' : '240,205,130'},.16)`); a.addColorStop(1, 'rgba(0,0,0,0)'); g.fillStyle = a; g.fillRect(x - r, y - r, 2 * r, 2 * r); } noise(g, w, h, 5000, .16, '80,45,10', '255,230,170', 2); });
  // riveted sheet, ribbed deck plate, punched walkway, chain, veneer, deco carpet, brocade
  T.rivet = tex(1024, 1024, (g, w, h) => { g.fillStyle = '#a7aaa8'; g.fillRect(0, 0, w, h); for (let i = 0; i < 900; i++) { g.strokeStyle = `rgba(${rnd() < .5 ? '255,255,255' : '70,74,76'},${rnd() * .07})`; g.lineWidth = 1 + rnd() * 2; const x = rnd() * w, y = rnd() * h; g.beginPath(); g.moveTo(x, y); g.lineTo(x + rnd() * 14 - 7, y + 60 + rnd() * 300); g.stroke(); } for (let i = 0; i < 26; i++) { const x = rnd() * w, y = rnd() * h, r = 60 + rnd() * 170, a = g.createRadialGradient(x, y, 0, x, y, r); a.addColorStop(0, `rgba(66,64,58,${.05 + rnd() * .1})`); a.addColorStop(1, 'rgba(66,64,58,0)'); g.fillStyle = a; g.fillRect(x - r, y - r, 2 * r, 2 * r); }
    const rv = (x, y) => { g.fillStyle = 'rgba(40,42,44,.5)'; g.beginPath(); g.arc(x + 1.5, y + 2, 6.5, 0, 7); g.fill(); g.fillStyle = '#b9bcba'; g.beginPath(); g.arc(x, y, 5.6, 0, 7); g.fill(); g.fillStyle = 'rgba(255,255,255,.65)'; g.beginPath(); g.arc(x - 1.6, y - 1.8, 2, 0, 7); g.fill(); }; for (const k of [0, 512]) { g.fillStyle = 'rgba(40,42,44,.55)'; g.fillRect(k, 0, 3, h); g.fillRect(0, k, w, 3); for (let q = 16; q < 1024; q += 32) { rv(k + 18, q); rv(k ? k - 18 : w - 18, q); rv(q, k + 18); } } });
  T.tread = tex(256, 256, (g, w, h) => { g.fillStyle = '#6c6a66'; g.fillRect(0, 0, w, h); for (let x = 0; x < w; x += 16) { g.fillStyle = 'rgba(220,216,206,.34)'; g.fillRect(x, 0, 4, h); g.fillStyle = 'rgba(14,13,12,.5)'; g.fillRect(x + 8, 0, 6, h); } noise(g, w, h, 3000, .2, '30,26,20', '190,184,170'); });
  T.perf = tex(128, 128, (g, w, h) => { g.fillStyle = '#c4c6c4'; g.fillRect(0, 0, w, h); for (const [x, y] of [[32, 32], [96, 32], [0, 96], [64, 96], [128, 96]]) { g.fillStyle = 'rgba(255,255,255,.7)'; g.beginPath(); g.arc(x - 1, y - 2, 21, 0, 7); g.fill(); g.globalCompositeOperation = 'destination-out'; g.beginPath(); g.arc(x, y, 18, 0, 7); g.fill(); g.globalCompositeOperation = 'source-over'; } });
  T.chain = tex(64, 128, (g, w, h) => { g.lineWidth = 11; g.strokeStyle = '#fff'; g.beginPath(); g.ellipse(32, 38, 16, 30, 0, 0, 7); g.stroke(); g.fillStyle = '#d5d5d5'; g.fillRect(26, 62, 12, 66); g.fillRect(26, 0, 12, 14); });
  T.veneer = tex(1024, 1024, (g, w, h) => { const a = g.createLinearGradient(0, 0, w, 0); for (let i = 0; i <= 8; i++) a.addColorStop(i / 8, ['#8c6431', '#9a7039', '#805827', '#a67b44'][i % 4 == 0 ? 0 : i % 4]); g.fillStyle = a; g.fillRect(0, 0, w, h); for (let i = 0; i < 1100; i++) { g.strokeStyle = `rgba(${rnd() < .55 ? '70,42,14' : '214,162,96'},${rnd() * .16})`; g.lineWidth = .6 + rnd() * 2.4; const x = rnd() * w, b = rnd() * 26 - 13; g.beginPath(); g.moveTo(x, -5); g.bezierCurveTo(x + b, h * .3, x - b, h * .65, x + b * .4, h + 5); g.stroke(); } for (let i = 0; i < 7; i++) { const x = rnd() * w, y = rnd() * h; for (let k = 1; k < 9; k++) { g.strokeStyle = 'rgba(70,32,10,.16)'; g.lineWidth = 2; g.beginPath(); g.ellipse(x, y, k * 5, k * 26, 0, 0, 7); g.stroke(); } } });
  T.deco = tex(512, 512, (g, w, h) => { g.fillStyle = '#54141f'; g.fillRect(0, 0, w, h); const tan = '#a9805a', tn2 = '#8b6746', gr = '#77766f'; const motif = (x, y, f) => { g.save(); g.translate(x, y); g.scale(f, 1); g.fillStyle = tan; g.beginPath(); g.moveTo(-118, 0); g.lineTo(-62, -40); g.lineTo(-8, 0); g.lineTo(-62, 40); g.closePath(); g.fill(); g.fillStyle = '#54141f'; g.beginPath(); g.moveTo(-88, 0); g.lineTo(-62, -18); g.lineTo(-36, 0); g.lineTo(-62, 18); g.closePath(); g.fill(); g.fillStyle = gr; g.beginPath(); g.moveTo(-74, 0); g.lineTo(-62, -8); g.lineTo(-50, 0); g.lineTo(-62, 8); g.fill(); g.fillStyle = tn2; for (let i = 0; i < 4; i++) g.fillRect(6 + i * 15, -46 + i * 5, 8, 78); g.strokeStyle = tan; g.lineWidth = 7; for (let i = 0; i < 3; i++) { g.beginPath(); g.moveTo(-104 + i * 18, 58 + i * 14); g.lineTo(-20 + i * 6, 58 + i * 14); g.lineTo(36, 34 + i * 16); g.stroke(); } g.fillStyle = gr; g.fillRect(76, -34, 34, 34); g.fillStyle = tan; g.beginPath(); g.moveTo(76, 12); g.lineTo(122, 12); g.lineTo(76, 52); g.fill(); g.restore(); }; for (const [x, y, f] of [[128, 100, 1], [384, 100, -1], [128, 356, -1], [384, 356, 1], [0, 228, 1], [256, 228, -1], [512, 228, 1], [0, 484, -1], [256, 484, 1], [512, 484, -1], [256, -28, 1], [0, -28, -1], [512, -28, -1]]) motif(x, y, f * .92); noise(g, w, h, 16000, .22, '30,6,10', '220,180,140', 3); });
  T.brocade = tex(256, 256, (g, w, h) => { g.fillStyle = '#a5805e'; g.fillRect(0, 0, w, h); for (let i = 0; i < 230; i++) { g.save(); g.translate(rnd() * w, rnd() * h); g.rotate((rnd() * 4 | 0) * .785); g.fillStyle = ['#a4583a', '#8b8270', '#bd9a74', '#7e5a42'][rnd() * 4 | 0]; g.globalAlpha = .6; const a = 8 + rnd() * 18; g.fillRect(0, 0, a, 5); g.fillRect(0, 0, 5, a * .7); g.restore(); } noise(g, w, h, 5000, .16); });
  // B deck: marbled lino in basket weave, ribbed rubber, dimpled kitchen plate
  T.marble = tex(512, 512, (g, w, h) => { g.fillStyle = '#4b1518'; g.fillRect(0, 0, w, h); for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) { const v = (x + y) % 2; g.save(); g.beginPath(); g.rect(x * 128, y * 128, 128, 128); g.clip(); g.fillStyle = v ? '#521a1b' : '#461316'; g.fillRect(x * 128, y * 128, 128, 128); for (let i = 0; i < 46; i++) { g.fillStyle = `rgba(${rnd() < .6 ? '176,120,88' : '20,4,6'},${rnd() * .4})`; const a = x * 128 + rnd() * 128, b = y * 128 + rnd() * 128, l = 8 + rnd() * 34; v ? g.fillRect(a, b, l, 1.6) : g.fillRect(a, b, 1.6, l); } g.strokeStyle = 'rgba(14,3,5,.5)'; g.lineWidth = 1.4; for (let i = 0; i <= 4; i++) { g.beginPath(); v ? (g.moveTo(x * 128, y * 128 + i * 32), g.lineTo(x * 128 + 128, y * 128 + i * 32)) : (g.moveTo(x * 128 + i * 32, y * 128), g.lineTo(x * 128 + i * 32, y * 128 + 128)); g.stroke(); } g.restore(); } });
  T.rubber = tex(256, 256, (g, w, h) => { g.fillStyle = '#2b2623'; g.fillRect(0, 0, w, h); for (let y = 0; y < h; y += 16) { g.fillStyle = 'rgba(150,138,124,.34)'; g.fillRect(0, y, w, 5); g.fillStyle = 'rgba(0,0,0,.5)'; g.fillRect(0, y + 9, w, 6); } noise(g, w, h, 2600, .12); });
  T.dimple = tex(128, 128, (g, w, h) => { g.fillStyle = '#8b8c86'; g.fillRect(0, 0, w, h); for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) { const X = x * 32 + 16 + (y % 2 ? 16 : 0), Y = y * 32 + 16; for (const q of [X, X - 128]) { g.fillStyle = 'rgba(40,40,38,.45)'; g.beginPath(); g.ellipse(q + 1, Y + 2, 9, 6, .7, 0, 7); g.fill(); g.fillStyle = '#a9aaa3'; g.beginPath(); g.ellipse(q, Y, 8, 5, .7, 0, 7); g.fill(); } } });
  T.grass = tex(512, 512, (g, w, h) => { g.fillStyle = '#5e7040'; g.fillRect(0, 0, w, h); for (let i = 0; i < 9000; i++) { g.fillStyle = `rgba(${rnd() < .5 ? '40,56,24' : '142,150,84'},${rnd() * .3})`; g.fillRect(rnd() * w, rnd() * h, 2, 3 + rnd() * 6); } });
  T.paint = tex(256, 256, (g, w, h) => { g.fillStyle = '#fff'; g.fillRect(0, 0, w, h); noise(g, w, h, 1600, .07); for (let i = 0; i < 16; i++) { g.fillStyle = `rgba(0,0,0,${rnd() * .05})`; g.fillRect(rnd() * w, 0, 3 + rnd() * 20, h); } });
}

/* ---------- one atlas for dials, signs and small pictures ---------- */
const AS = 2048; let actx, ax = 4, ay = 4, ah = 0; export let atlasTex;
export function initAtlas() { const c = canvas(AS, AS, g => { g.fillStyle = '#ddd'; g.fillRect(0, 0, AS, AS); actx = g; }); atlasTex = new THREE.CanvasTexture(c); atlasTex.colorSpace = THREE.SRGBColorSpace; atlasTex.anisotropy = 8; }
export function cell(w, h, draw) { // -> uv rect
  if (ax + w + 4 > AS) { ax = 4; ay += ah + 6; ah = 0; }
  if (ay + h > AS) console.warn('atlas full');
  actx.save(); actx.translate(ax, ay); actx.beginPath(); actx.rect(-1, -1, w + 2, h + 2); actx.clip(); draw(actx, w, h); actx.restore();
  const r = [(ax + .5) / AS, 1 - (ay + h - .5) / AS, (ax + w - .5) / AS, 1 - (ay + .5) / AS]; ax += w + 6; ah = Math.max(ah, h); return r;
}

/* ---------- materials ---------- */
export const M = {};
const std = (o) => new THREE.MeshStandardMaterial(o);
export function makeMaterials() {
  const I = .32; // rooms get less of the hall's reflected light
  const inn = (color, o = {}) => std({ color, roughness: .85, envMapIntensity: I, ...o });
  M.skin = std({ map: T.skin, bumpMap: T.skinB, bumpScale: 2.4, roughness: .5, metalness: .38, vertexColors: true });
  M.skinIn = inn('#b9a696', { map: T.skin, side: THREE.BackSide, roughness: .95, envMapIntensity: .5 }); M.skinIn.defines = { ...M.skinIn.defines, HL_NOSUN: '' };      // red-brown inside against the sun
  M.podskin = std({ color: '#c0c4c3', roughness: .42, metalness: .5, map: T.paint });
  M.girder = std({ color: '#5f8fb8', map: T.lattice, alphaTest: .45, side: THREE.DoubleSide, roughness: .45, metalness: .55 });
  M.blue = std({ color: '#5684ab', roughness: .45, metalness: .5 });
  M.cell = std({ map: T.cell, roughness: .7, side: THREE.DoubleSide, envMapIntensity: .8 });
  M.net = inn('#d9d2bd', { map: T.weave, side: THREE.DoubleSide });
  M.alu = std({ color: '#a9adb0', roughness: .32, metalness: .85 });
  M.chrome = std({ color: '#e6e8ea', roughness: .14, metalness: 1 });
  M.drill = std({ color: '#a9adaf', map: T.holes, alphaTest: .5, side: THREE.DoubleSide, roughness: .4, metalness: .7 });
  M.steel = std({ color: '#7d8388', roughness: .5, metalness: .7 });
  M.dark = std({ color: '#23262a', roughness: .5, metalness: .4 });
  M.black = std({ color: '#121315', roughness: .35, metalness: .2 });
  M.brass = std({ color: '#c39a4a', roughness: .3, metalness: .9 });
  M.rubber = std({ color: '#1b1b1c', roughness: .95 });
  M.white = inn('#eceae2'); M.enamel = inn('#f1efe8', { roughness: .3 }); M.linen = inn('#f4f1e8');
  M.fabric = inn('#ffffff', { map: T.fabric }); M.ceil = inn('#d6cfae', { map: T.fabric });
  M.carpet = inn('#ffffff', { map: T.carpet, roughness: 1 }); M.carpetC = inn('#ffffff', { map: T.carpetC, roughness: 1 }); M.lino = inn('#ffffff', { map: T.lino });
  M.redS = inn('#8f1519', { map: T.weave }); M.brownS = inn('#b8602c', { map: T.weave }); M.blueS = inn('#22344c', { roughness: .5 }); M.navy = inn('#2f5a7c');
  M.coral = inn('#d49c80', { map: T.weave }); M.greyW = inn('#b9bcbc', { map: T.weave }); M.blueW = inn('#a9c0cc', { map: T.weave }); M.beigeW = inn('#dccfae', { map: T.weave });
  M.orange = inn('#c4521f', { map: T.weave }); M.pig = inn('#ffffff', { map: T.pig, roughness: .6 }); M.wood = inn('#ffffff', { map: T.wood, roughness: .35 });
  M.plank = inn('#ffffff', { map: T.plank }); M.canvas = inn('#d8d2c0', { map: T.weave, side: THREE.DoubleSide }); M.green = inn('#5a6a58'); M.greyM = std({ color: '#878d90', roughness: .55, metalness: .3, envMapIntensity: .6 });
  M.bottle = std({ color: '#1f3a22', roughness: .1, metalness: .1 }); M.leaf = inn('#3f6b35'); M.flower = inn('#e8c12c'); M.redP = std({ color: '#a3211c', roughness: .5 }); M.yellow = std({ color: '#d5a021', roughness: .6 });
  M.atlas = std({ map: atlasTex, roughness: .55, envMapIntensity: .4 }); Object.assign(M.atlas, { polygonOffset: true, polygonOffsetFactor: 0, polygonOffsetUnits: -4 }); /* signs seen from far away stay before their wall */ M.atlasGlow = new THREE.MeshBasicMaterial({ map: atlasTex });
  M.wallA = inn('#ffffff', { map: T.fabric }); M.dado = inn('#eceae2'); M.batten = inn('#c9c19c'); M.carwall = inn('#eceae2'); M.rivet = std({ color: '#ffffff', map: T.rivet, roughness: .48, metalness: .6, envMapIntensity: .8 }); M.tread = std({ map: T.tread, roughness: .6, metalness: .45, envMapIntensity: .5 }); M.perf = std({ color: '#a3a6a5', map: T.perf, alphaTest: .5, side: THREE.DoubleSide, roughness: .4, metalness: .7, envMapIntensity: .8 }); M.chain = std({ color: '#a4a8aa', map: T.chain, alphaTest: .5, side: THREE.DoubleSide, roughness: .4, metalness: .8 }); M.shade = new THREE.MeshBasicMaterial({ color: '#ffdfae' }); M.shade.color.multiplyScalar(1.7);
  M.wallB = inn('#eceae2'); M.leather = inn('#22344c', { roughness: .45 }); M.ribs = inn('#ffffff', { map: T.lino }); M.kit = std({ color: '#f1efe8', roughness: .35, metalness: 0, envMapIntensity: .4 }); M.kfloor = inn('#ffffff', { map: T.lino }); M.barF = std({ color: '#121315', roughness: .3, metalness: .2, envMapIntensity: .6 }); M.barT = inn('#f1efe8', { roughness: .3 }); M.exh = std({ color: '#5c4638', roughness: .65, metalness: .5 }); M.copper = std({ color: '#c46a3c', roughness: .28, metalness: .9 });
  for (let i = 0; i < 4; i++) { M['cab' + i] = inn('#fff', { map: T.weave, side: THREE.DoubleSide }); M['cvn' + i] = inn('#fff', { map: T.weave, side: THREE.DoubleSide }); } M.blanket = inn('#c4521f', { map: T.weave }); M.wash = inn('#eceae2', { side: THREE.DoubleSide }); M.wallM = inn('#b9bcbc', { side: THREE.DoubleSide, map: T.weave }); M.seatM = inn('#22344c', { roughness: .5 });
  M.gshell = std({ color: '#c0c4c3', roughness: .42, metalness: .5, map: T.paint, side: THREE.DoubleSide }); M.gm = std({ color: '#d3d5d3', map: T.satin, roughness: .46, metalness: .5, envMapIntensity: .9, side: THREE.DoubleSide }); M.gmd = std({ color: '#8b8b84', map: T.satin, roughness: .5, metalness: .5, envMapIntensity: .8, side: THREE.DoubleSide }); M.rib = std({ color: '#cdcfcd', map: T.rib, alphaTest: .5, roughness: .45, metalness: .5, envMapIntensity: .9, side: THREE.DoubleSide }); M.cast = std({ color: '#b4b5b2', map: T.satin, roughness: .42, metalness: .6 }); M.bake = std({ color: '#3a1712', roughness: .22, metalness: .05 }); M.obrass = std({ color: '#86703f', map: T.satin, roughness: .5, metalness: .7 }); M.bulb = std({ color: '#fff6e0', roughness: .05, transparent: true, opacity: .4, emissive: '#ffb861', emissiveIntensity: 1.1, depthWrite: false }); M.gceil = std({ color: '#d2cfc4', map: T.satin, roughness: .6, metalness: .3, envMapIntensity: .7, side: THREE.DoubleSide }); M.gfloor = std({ color: '#5a554c', map: T.satin, roughness: .55, metalness: .1, envMapIntensity: .5, side: THREE.DoubleSide }); M.pipe = std({ color: '#a89f88', roughness: .5, metalness: .3 }); M.ycable = inn('#b98f2c'); M.ybox = inn('#b8923a'); M.woodL = inn('#e2c39a', { map: T.veneer, roughness: .4 }); M.rim = inn('#8a5230', { map: T.wood, roughness: .3 }); M.knob = std({ color: '#0e0f10', roughness: .25 });
  M.glass = std({ color: '#cfe2ea', roughness: .06, metalness: .1, transparent: true, opacity: .2, depthWrite: false, side: THREE.DoubleSide, envMapIntensity: 1.4 });
  M.glassO = std({ color: '#26343d', roughness: .08, metalness: .5, transparent: true, opacity: .42, depthWrite: false });
  M.lamp = new THREE.MeshBasicMaterial({ color: '#fff1c9' }); M.lamp.color.multiplyScalar(2.6);
  M.concrete = std({ map: T.concrete, roughness: .85, envMapIntensity: .55 }); M.sheet = std({ map: T.sheet, roughness: .7, metalness: .25, side: THREE.DoubleSide, envMapIntensity: .7 });
  M.hgirder = std({ color: '#69736d', map: T.lattice, alphaTest: .45, side: THREE.DoubleSide, roughness: .7, metalness: .3 }); M.hsteel = std({ color: '#5d6762', roughness: .7, metalness: .3 });
  M.brick = std({ color: '#9a8f80', roughness: .95 }); M.grass = std({ map: T.grass, roughness: 1 }); M.propwood = std({ color: '#3b2a1e', roughness: .35, metalness: .25 }); M.timber = std({ color: '#a98253', map: T.paint, roughness: .9 });
  M.skinT = inn('#c79c83'); M.uni = inn('#2a3550'); M.overall = inn('#8391a0'); M.whiteC = inn('#ebe8df');
  for (const k of ['fabric', 'ceil', 'white', 'greyW', 'navy', 'carpet', 'lino', 'plank', 'beigeW', 'enamel', 'wallA', 'dado', 'batten', 'carwall', 'rivet', 'tread', 'wallB', 'ribs', 'kfloor', 'barF', 'barT']) M[k].side = THREE.DoubleSide;
  Object.assign(M, { suit1: inn('#8a4a26', { map: T.leather, roughness: .5 }), suit2: inn('#3a2c26', { map: T.leather, roughness: .5 }), trench: inn('#a08e6c', { map: T.weave }), wool: inn('#7a6655', { map: T.weave }), tweed: inn('#74705c', { map: T.weave }), denim: inn('#a3adb8', { map: T.weave }), sack: inn('#c4b189', { map: T.weave }), kraft: inn('#a87f52', { map: T.paint }), paper: inn('#e9e2cc') });
  M.linen.map = T.linen; M.leather.map = M.seatM.map = T.leather; M.blueS.map = T.leather; for (const k of ['uni', 'overall', 'canvas', 'net']) M[k].map = T.weave;
  // relief from the same pictures, and wear: every surface a little uneven in colour and shine, from its place in the world
  const bump = { fabric: 1, ceil: .7, linen: 1.2, wood: .8, plank: 2, concrete: 1.4, tread: 2, pig: 1, brick: 1, timber: 1, canvas: 1.4, leather: 1.6, seatM: 1.6, suit1: 1.8, suit2: 1.8, trench: 1.5, wool: 1.8, tweed: 1.8, denim: 1.2, sack: 2, uni: 1.4, coral: 1, greyW: 1, beigeW: 1, blueW: 1, orange: 1.6, blanket: 2, lino: .5, carpetC: 1.5, sheet: 1.5, cell: .6 }; for (const k in bump) if (M[k].map) { M[k].bumpMap = M[k].map; M[k].bumpScale = bump[k]; } M.rivet.bumpMap = T.rivetB; M.rivet.bumpScale = 3;
  const wear = { gceil: [.25, 1.2, 0], gfloor: [.5, 1.1, 0], woodL: [.2, 2, 0], gm: [.26, 1.3, 1], gmd: [.3, 1.3, 1], cast: [.2, 3, 0], obrass: [.5, 6, 0], skin: [.17, .16, 1], podskin: [.3, .7, 1], alu: [.3, 1.6, 1], greyM: [.34, 1.4, 1], steel: [.4, 1.6, 1], drill: [.3, 1.5, 1], girder: [.35, .8, 1], blue: [.3, 1, 1], hgirder: [.5, .4, 1], hsteel: [.5, .4, 1], sheet: [.5, .22, 1], concrete: [.22, .3, 0], brick: [.45, .5, 1], rivet: [.36, 1.1, 1], carwall: [.3, 1.1, 1], wash: [.3, 1, 1], barF: [.25, 1.2, 1], kit: [.24, 1.6, 1], tread: [.5, 1, 0], perf: [.3, 1, 0], wallA: [.22, .9, 1], dado: [.22, .9, 1], batten: [.2, 1, 0], wallM: [.22, .9, 1], fabric: [.12, .8, 1], ceil: [.12, .7, 0], wallB: [.16, .8, 1], white: [.14, .9, 1], enamel: [.12, 1.5, 0], carpet: [.3, 1.1, 0], lino: [.3, .9, 0], ribs: [.4, .9, 0], leather: [.35, 2.4, 0], suit1: [.5, 3, 0], suit2: [.4, 3, 0], redS: [.2, 2, 0], brownS: [.2, 2, 0], timber: [.4, 1, 0], wood: [.25, 1.6, 0], brass: [.3, 5, 0], cell: [.24, .4, 1], canvas: [.25, 1, 1], blanket: [.25, 3, 0], sack: [.4, 3, 0], grass: [.35, .03, 0], pig: [.3, 1.4, 0], barT: [.2, 1.5, 0], kfloor: [.35, 1, 0] };
  for (const k in wear) wearOn(M[k], ...wear[k]);
  for (const k in M) M[k].name = k;
}
// two looks for the same rooms. 'warm': veneer, deco carpet, bare metal. '1936': cream silk, red and brown cloth, blue girders, as in the colour photographs
export function setLook(warm) {
  const f = (k, color, map, o = {}) => { M[k].color.set(color); if (map !== undefined && M[k].map !== map) { M[k].map = map; M[k].needsUpdate = true; } if (M[k].map && k != 'girder' && k != 'blue') { const b = M[k].map == T.rivet ? T.rivetB : M[k].map; if (M[k].bumpMap != b) { M[k].bumpMap = b; M[k].needsUpdate = true; } M[k].bumpScale = { carpet: 2.2, redS: 1.8, brownS: 1.8, ribs: 3, kfloor: 3, carwall: 3, wash: 3, barF: 3, lino: .8 }[k] || 1; } Object.assign(M[k], o); };
  f('wallA', warm ? '#ffdcb6' : '#ffffff', warm ? T.veneer : T.fabric, { roughness: warm ? .38 : .85 }); f('dado', warm ? '#ffd7ae' : '#eceae2', warm ? T.veneer : T.fabric, { roughness: warm ? .38 : .8 }); f('batten', warm ? '#b99a7c' : '#c9c19c', warm ? T.veneer : T.fabric, { roughness: warm ? .4 : .85 });
  f('carpet', '#ffffff', warm ? T.deco : T.carpet); f('redS', warm ? '#cdbfae' : '#8f1519', warm ? T.brocade : T.weave); f('brownS', warm ? '#ffffff' : '#b8602c', warm ? T.brocade : T.weave); f('ceil', warm ? '#fbf1ea' : '#e4dfcc'); M.ceil.emissive.set(warm ? '#ffe6cf' : '#f2ecd8'); M.ceil.emissiveIntensity = .13;
  ['#d49c80', '#b9bcbc', '#dccfae', '#a9c0cc'].forEach((c, i) => { f('cab' + i, warm ? '#f2e4c6' : c, warm ? T.fabric : T.weave); f('cvn' + i, warm ? '#ffdcb6' : c, warm ? T.veneer : T.weave, { roughness: warm ? .38 : .85 }); }); f('blanket', warm ? '#7d6b58' : '#c4521f'); f('wash', warm ? '#d8dada' : '#eceae2', warm ? T.rivet : T.paint, { metalness: warm ? .45 : 0, roughness: warm ? .45 : .8 }); f('wallM', warm ? '#dccdb4' : '#b9bcbc', warm ? T.veneer : T.weave, { roughness: warm ? .38 : .85 }); f('seatM', warm ? '#4a4a42' : '#22344c');
  f('wallB', warm ? '#e3cfa4' : '#eceae2'); f('navy', warm ? '#cfb184' : '#2f5a7c'); f('leather', warm ? '#5d1c1d' : '#22344c'); f('lino', '#ffffff', warm ? T.marble : T.lino, { roughness: warm ? .38 : .85 }); f('ribs', '#ffffff', warm ? T.rubber : T.lino); f('kfloor', '#ffffff', warm ? T.dimple : T.lino); f('kit', warm ? '#a4a7a7' : '#f1efe8', warm ? T.paint : null, { metalness: warm ? .45 : 0, roughness: .36 }); f('barF', warm ? '#b0b4b5' : '#121315', warm ? T.rivet : null, { metalness: warm ? .4 : .2, roughness: .34 }); f('barT', warm ? '#c9a184' : '#f1efe8', warm ? T.veneer : null);
  f('carwall', warm ? '#ffffff' : '#e9e7df', warm ? T.rivet : T.paint, { metalness: warm ? .6 : 0, roughness: warm ? .48 : .8 }); f('girder', warm ? '#a3a7a6' : '#5f8fb8'); f('blue', warm ? '#959a9b' : '#5684ab');
}
export function wearOn(m, a, s, streak) {
  m.onBeforeCompile = sh => { sh.vertexShader = sh.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vWp;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvWp=(modelMatrix*vec4(transformed,1.)).xyz;');
    sh.fragmentShader = sh.fragmentShader.replace('#include <common>', `#include <common>
varying vec3 vWp; float wH(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float wN(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(wH(i),wH(i+vec3(1,0,0)),f.x),mix(wH(i+vec3(0,1,0)),wH(i+vec3(1,1,0)),f.x),f.y),mix(mix(wH(i+vec3(0,0,1)),wH(i+vec3(1,0,1)),f.x),mix(wH(i+vec3(0,1,1)),wH(i+vec3(1,1,1)),f.x),f.y),f.z);} float wR=0.;`)
      .replace('#include <map_fragment>', `#include <map_fragment>
{vec3 q=vWp*${s.toFixed(3)};float n=wN(q)*.5+wN(q*2.7+7.)*.3+wN(q*7.1+3.)*.2;${streak ? `float k=wN(vec3(vWp.x*${(s * 7).toFixed(3)},vWp.y*${(s * .7).toFixed(3)},vWp.z*${(s * 7).toFixed(3)}));n=mix(n,k,.38);` : ''}float d=smoothstep(.42,.8,n);wR=n-.5;diffuseColor.rgb*=1.+${a.toFixed(3)}*(.55*(.5-n)-.75*d);diffuseColor.rgb=mix(diffuseColor.rgb,diffuseColor.rgb*vec3(.9,.8,.66),d*${(a * .8).toFixed(3)});}`)
      .replace('#include <roughnessmap_fragment>', `#include <roughnessmap_fragment>\nroughnessFactor=clamp(roughnessFactor+wR*${(a * 1.5).toFixed(3)},.06,1.);`); };
  m.customProgramCacheKey = () => 'wear' + a + '_' + s + '_' + streak; m.userData.wear = [a, s, streak];
}
// box-mapped texture size in metres
const WUV = { fabric: .5, ceil: .5, linen: 1.1, leather: .5, seatM: .5, blueS: .5, suit1: .4, suit2: .4, trench: .16, wool: .14, tweed: .14, denim: .1, sack: .22, uni: .1, overall: .12, kraft: .6, carpet: 1.5, carpetC: 1.1, lino: 1.1, redS: .6, brownS: .6, coral: .22, greyW: .22, blueW: .22, beigeW: .22, orange: .2, pig: 1.5, wood: 1.4, plank: 2, canvas: .6, net: .5, concrete: 12, sheet: 8, grass: 14, podskin: 3, timber: 2, wallA: 1.3, dado: 1.3, batten: 1.3, cab0: .6, cab1: .6, cab2: .6, cab3: .6, cvn0: 1.3, cvn1: 1.3, cvn2: 1.3, cvn3: 1.3, wallM: 1.3, wash: 1.6, blanket: .11, gm: 1.4, gmd: 1.4, gshell: 3, gceil: 1.6, gfloor: 1.8, woodL: 1.2, rim: .4, cast: .5, obrass: .5, tread: .5, ribs: .5, kfloor: .3, barF: 1.6, barT: 1.3, kit: 1.5, perf: .16, rivet: 1.6, carwall: 1.6 };

/* ---------- batcher: many parts, one mesh per material ---------- */
const UP = new THREE.Vector3(0, 1, 0), _m = new THREE.Matrix4(), _q = new THREE.Quaternion(), _v = new THREE.Vector3(), _s = new THREE.Vector3();
const gBox = new THREE.BoxGeometry(1, 1, 1), cylCache = {}, SPH = {};
const gCyl = (n, t = 1, open = false) => cylCache[n + '_' + t + open] ||= new THREE.CylinderGeometry(t, 1, 1, n, 1, open);
export const PICS = new URLSearchParams(location.search).has('test') ? [] : null; // for tools/hindenburg/cut.py
export const PRIMS = PICS ? [] : null; let PG = 0, PD = 0; // for tools/hindenburg/loose.py
export const LIVE = [], PARTS = {}; // dials with a needle, and parts that move
const liveOn = (B, uv, m, r) => (B.live ||= []).push({ n: uv.live, uv, m: B.top.clone().multiply(m), r });
export class Batch {
  constructor(name) { this.name = name; this.parts = {}; this.stack = [new THREE.Matrix4()]; }
  get top() { return this.stack[this.stack.length - 1]; }
  // what f makes goes into a heap of its own, so that it can be taken off the ship later (the passengers' things, when there are none)
  apart(f) { const keep = this.parts; this.parts = this.pax ||= {}; try { f(); } finally { this.parts = keep; } return this; }
  at(x, y, z, ry, f, s = 1) { const m = new THREE.Matrix4().compose(new THREE.Vector3(x, y, z), new THREE.Quaternion().setFromAxisAngle(UP, ry || 0), new THREE.Vector3(s, s, s)); this.stack.push(this.top.clone().multiply(m)); f(this); this.stack.pop(); return this; }
  // f draws a thing standing on a shelf: it is moved, and if need be made smaller, until it stays within hw to either side and hd to front and back
  fit(x, y, z, ry, hw, hd, f) { const n = {}; for (const k in this.parts) n[k] = this.parts[k].length; return this.at(x, y, z, ry, () => { f(this); const T = this.top, I = T.clone().invert(), bx = new THREE.Box3(), v = new THREE.Vector3(), mine = []; for (const k in this.parts) for (const g of this.parts[k].slice(n[k] || 0)) { mine.push(g); const p = g.attributes.position; for (let i = 0; i < p.count; i++) bx.expandByPoint(v.fromBufferAttribute(p, i).applyMatrix4(I)); } if (!mine.length) return; const w = bx.max.x - bx.min.x, d = bx.max.z - bx.min.z, s = Math.min(1, 2 * hw / w, 2 * hd / d), c = (a, b, h) => { a *= s; b *= s; return a < -h ? -h - a : b > h ? h - b : 0; }, ox = c(bx.min.x, bx.max.x, hw), oz = c(bx.min.z, bx.max.z, hd); if (s > .999 && !ox && !oz) return; const m = T.clone().multiply(new THREE.Matrix4().makeTranslation(ox, 0, oz)).multiply(new THREE.Matrix4().makeScale(s, s, s)).multiply(I); for (const g of mine) g.applyMatrix4(m); }); }
  atM(m, f) { this.stack.push(this.top.clone().multiply(m)); f(this); this.stack.pop(); return this; }
  geo(mat, g, m) {
    const c = g.clone(); if (m) c.applyMatrix4(m); c.applyMatrix4(this.top); const neg = this.top.determinant() < 0;
    for (const k of Object.keys(c.attributes)) if (!['position', 'normal', 'uv', 'color'].includes(k) || (k == 'color' && mat != 'skin')) c.deleteAttribute(k);
    if (!c.index) c.setIndex([...Array(c.attributes.position.count).keys()]); if (neg) { const I = c.index; for (let i = 0; i < I.count; i += 3) { const t = I.getX(i + 1); I.setX(i + 1, I.getX(i + 2)); I.setX(i + 2, t); } }
    if (!c.attributes.uv) c.setAttribute('uv', new THREE.BufferAttribute(new Float32Array(c.attributes.position.count * 2), 2));
    if (PRIMS && !/^(card|move|art|props)/.test(this.name)) { c.computeBoundingBox(); const q = c.boundingBox, s = this._sg; if (!PD) PG++; PRIMS.push([PG, s ? [...s[0].clone().applyMatrix4(this.top), ...s[1].clone().applyMatrix4(this.top), s[2], s[3]] : 0, ...q.min, ...q.max, this.name, mat]); }
    (this.parts[mat] ||= []).push(c); return this;
  }
  seg(a, b, r, k, f) { this._sg = [a.clone(), b.clone(), r, k]; f(); this._sg = null; return this; }
  box(mat, x, y, z, sx, sy, sz, ry = 0, rx = 0, rz = 0) { _q.setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')); return this.geo(mat, gBox, _m.compose(_v.set(x, y, z), _q, _s.set(sx, sy, sz))); }
  // cylinder between two points
  rod(mat, a, b, r, n = 6, r2 = r) { const A = Array.isArray(a) ? new THREE.Vector3(...a) : a, B = Array.isArray(b) ? new THREE.Vector3(...b) : b, d = B.clone().sub(A), l = d.length(); if (l < 1e-5) return this; _q.setFromUnitVectors(UP, d.divideScalar(l)); if (PRIMS) this._sg = [A.clone(), B.clone(), r, 0]; this.geo(mat, gCyl(n, r2 / r), _m.compose(A.clone().add(B).multiplyScalar(.5), _q, _s.set(r, l, r))); this._sg = null; return this; }
  path(mat, pts, r, n = 6) { if (!PD) PG++; PD++; for (let i = 0; i < pts.length - 1; i++) this.rod(mat, pts[i], pts[i + 1], r, n); if (r > .012) for (let i = 1; i < pts.length - 1; i++) { const p = pts[i]; Array.isArray(p) ? this.sph(mat, p[0], p[1], p[2], r, 1, Math.max(6, n)) : this.sph(mat, p.x, p.y, p.z, r, 1, Math.max(6, n)); } PD--; return this; }
  // bent pipe through the points, with smooth elbows
  tube(mat, pts, r, n = 10, k = 0) { const P = pts.map(p => Array.isArray(p) ? new THREE.Vector3(...p) : p); if (PRIMS) this._sg = [P[0].clone(), P[P.length - 1].clone(), r, 1]; this.geo(mat, new THREE.TubeGeometry(new THREE.CatmullRomCurve3(P, false, 'centripetal'), k || (P.length - 1) * 7, r, n, false)); this._sg = null; return this; }
  rbox(mat, x, y, z, sx, sy, sz, r = .03, ry = 0, rx = 0, rz = 0, seg = 2) { _q.setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')); return this.geo(mat, new RoundedBoxGeometry(sx, sy, sz, seg, Math.min(r, sx / 2.01, sy / 2.01, sz / 2.01)), _m.compose(_v.set(x, y, z), _q, _s.set(1, 1, 1))); }
  // dome-headed rivet at p, facing n
  riv(p, n, r = .008, mat = 'cast') { const N = n.clone().normalize(), a = (Math.abs(N.y) > .9 ? new THREE.Vector3(1, 0, 0) : UP).clone().cross(N).normalize(), c = N.clone().cross(a), P = [], Q = [], I = []; P.push(p.x + N.x * r * .6, p.y + N.y * r * .6, p.z + N.z * r * .6); Q.push(N.x, N.y, N.z); for (let i = 0; i < 6; i++) { const t = i * 1.0472, d = a.clone().multiplyScalar(Math.cos(t)).addScaledVector(c, Math.sin(t)); P.push(p.x + d.x * r, p.y + d.y * r, p.z + d.z * r); d.addScaledVector(N, .5).normalize(); Q.push(d.x, d.y, d.z); I.push(0, i + 1, (i + 1) % 6 + 1); } const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(Q, 3)); g.setIndex(I); return this.geo(mat, g); }
  rivs(A, B, n, step = .075, r = .008, mat) { const L = A.distanceTo(B), k = Math.max(1, Math.round(L / step)); for (let i = 0; i <= k; i++) this.riv(A.clone().lerp(B, i / k), n, r, mat); return this; }
  // flat sheet p00 p10 p11 p01 with a round-cornered opening: rim, bezel, rivets, pane
  pane(p, n, { m = .06, r = .11, th = .045, inside = 'gm', outside = 'podskin', glass = 'glass', bezel = 'cast', riv = .085, mt = m, mb = m } = {}) {
    const [a, b, c, d] = p, W = (a.distanceTo(b) + d.distanceTo(c)) / 2, H = (a.distanceTo(d) + b.distanceTo(c)) / 2, at = (u, v, k = 0) => a.clone().lerp(b, u).lerp(d.clone().lerp(c, u), v).addScaledVector(n, k), L = [], C = [[1, 0], [1, 1], [0, 1], [0, 0]], q = 6;
    C.forEach(([cu, cv], i) => { const u0 = cu ? 1 - (m + r) / W : (m + r) / W, v0 = cv ? 1 - (mt + r) / H : (mb + r) / H, s = -Math.PI / 2 + i * Math.PI / 2; for (let k = 0; k <= q; k++) { const t = s + k / q * Math.PI / 2; L.push([cu, cv, u0 + Math.cos(t) * r / W, v0 + Math.sin(t) * r / H]); } });
    const tri = (mat, k, ks) => { const P = [], I = []; L.forEach(l => { for (const e of [at(l[0], l[1], k), at(l[2], l[3], k)]) P.push(e.x, e.y, e.z); }); for (let i = 0; i < L.length; i++) { const x = i * 2, y = ((i + 1) % L.length) * 2; ks ? I.push(x, y, x + 1, y, y + 1, x + 1) : I.push(x, x + 1, y, y, x + 1, y + 1); } const g = new THREE.BufferGeometry(), N = n.clone().multiplyScalar(ks ? 1 : -1); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(L.flatMap(() => [N.x, N.y, N.z, N.x, N.y, N.z]), 3)); g.setIndex(I); if (new THREE.Vector3().fromArray(P, 3 * I[1]).sub(new THREE.Vector3().fromArray(P, 3 * I[0])).cross(new THREE.Vector3().fromArray(P, 3 * I[2]).sub(new THREE.Vector3().fromArray(P, 3 * I[0]))).dot(N) < 0) for (let i = 0; i < I.length; i += 3) { const t = I[i + 1]; I[i + 1] = I[i + 2]; I[i + 2] = t; } g.setIndex(I); this.geo(mat, g); };
    tri(inside, th, 1); if (outside) tri(outside, 0, 0); for (let i = 0; i < L.length; i++) { const l = L[i], e = L[(i + 1) % L.length]; this.quad(inside, at(l[2], l[3], 0), at(e[2], e[3], 0), at(e[2], e[3], th), at(l[2], l[3], th)); if (bezel) this.rod(bezel, at(l[2], l[3], th + .002), at(e[2], e[3], th + .002), .009, 5); }
    if (glass) { const g = new THREE.BufferGeometry(), P = []; const ce = at(.5, .5, th * .4); P.push(ce.x, ce.y, ce.z); L.forEach(l => { const e = at(l[2], l[3], th * .4); P.push(e.x, e.y, e.z); }); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setIndex(L.flatMap((_, i) => [0, i + 1, (i + 1) % L.length + 1])); g.computeVertexNormals(); this.geo(glass, g); }
    if (riv) for (const [u0, v0, u1, v1] of [[0, 0, 1, 0], [0, 1, 1, 1], [0, 0, 0, 1], [1, 0, 1, 1]]) { const ou = (m * .42) / W, ov = (Math.min(mt, mb) * .42) / H, f = (u, v) => at(Math.min(1 - ou, Math.max(ou, u)), Math.min(1 - ov, Math.max(ov, v)), th); this.rivs(f(u0, v0), f(u1, v1), n, riv, .0065); }
  }
  cyl(mat, x, y, z, r, h, n = 12, r2 = r) { return this.rod(mat, [x, y - h / 2, z], [x, y + h / 2, z], r, n, r2); }
  sph(mat, x, y, z, r, sy = 1, n = 10, sz = 1) { SPH[n] ||= new THREE.SphereGeometry(1, n, Math.max(5, n * .6 | 0)); return this.geo(mat, SPH[n], _m.compose(_v.set(x, y, z), _q.identity(), _s.set(r, r * sy, r * sz))); }
  torus(mat, x, y, z, r, t, axis = 'x', n = 24, arc = Math.PI * 2, e = null) { const g = new THREE.TorusGeometry(r, t, 6, n, arc); if (axis == 'x') g.rotateY(Math.PI / 2); if (axis == 'y') g.rotateX(Math.PI / 2); if (e) g.applyMatrix4(_m.makeRotationFromEuler(e)); return this.geo(mat, g, _m.makeTranslation(x, y, z)); }
  // a picture from the atlas: centre, size, facing (ry) and tilt (rx)
  pic(uv, x, y, z, w, h, ry = 0, rx = 0, mat = 'atlas', rz = 0) { if (PICS) PICS.push({ m: this.top.clone().multiply(new THREE.Matrix4().compose(new THREE.Vector3(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')), new THREE.Vector3(1, 1, 1))), w, h, b: this, mat: arguments[8] || 'atlas' }); if (uv.live) { const f = new THREE.Matrix4().compose(new THREE.Vector3(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')), new THREE.Vector3(1, 1, 1)); liveOn(this, uv, f, w / 2 * 55 / 59); } const g = new THREE.PlaneGeometry(w, h), u = g.attributes.uv; for (let i = 0; i < 4; i++) u.setXY(i, u.getX(i) ? uv[2] : uv[0], u.getY(i) ? uv[3] : uv[1]); _q.setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')); return this.geo(mat, g, _m.compose(_v.set(x, y, z), _q, _s.set(1, 1, 1))); }
  disc(uv, x, y, z, r, ry = 0, rx = 0) { if (uv.live) { liveOn(this, uv, new THREE.Matrix4().compose(new THREE.Vector3(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(rx, ry, 0, 'YXZ')), new THREE.Vector3(1, 1, 1)), r); if (uv.card) return this; } const g = new THREE.CircleGeometry(r, 32), u = g.attributes.uv, k = .985; for (let i = 0; i < u.count; i++) u.setXY(i, uv[0] + (uv[2] - uv[0]) * (.5 + (u.getX(i) - .5) * k), uv[1] + (uv[3] - uv[1]) * (.5 + (u.getY(i) - .5) * k)); _q.setFromEuler(new THREE.Euler(rx, ry, 0, 'YXZ')); return this.geo('atlas', g, _m.compose(_v.set(x, y, z), _q, _s.set(1, 1, 1))); }
  quad(mat, a, b, c, d, uv = [0, 0, 1, 1]) { const g = new THREE.BufferGeometry(), V = [a, b, c, d].map(p => Array.isArray(p) ? p : [p.x, p.y, p.z]); g.setAttribute('position', new THREE.Float32BufferAttribute(V.flat(), 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute([uv[0], uv[1], uv[2], uv[1], uv[2], uv[3], uv[0], uv[3]], 2)); g.setIndex([0, 1, 2, 0, 2, 3]); g.computeVertexNormals(); return this.geo(mat, g); }
  // triangular lattice girder between two points
  girder(mat, a, b, w, up) {
    const A = a.isVector3 ? a : new THREE.Vector3(...a), B = b.isVector3 ? b : new THREE.Vector3(...b), d = B.clone().sub(A), L = d.length(); if (L < .05) return this; d.normalize();
    let n = (up || (Math.abs(d.y) > .9 ? new THREE.Vector3(1, 0, 0) : UP)).clone(); n.addScaledVector(d, -n.dot(d)).normalize(); const s = d.clone().cross(n), P = [], U = [], N = [], I = [];
    const c = [n.clone().multiplyScalar(w * .58), n.clone().multiplyScalar(-w * .29).addScaledVector(s, w * .5), n.clone().multiplyScalar(-w * .29).addScaledVector(s, -w * .5)], v1 = Math.max(1, Math.round(L / (w * 1.15)));
    for (let i = 0; i < 3; i++) { const p = c[i], q = c[(i + 1) % 3], nn = p.clone().add(q).normalize(), o = P.length / 3; for (const [e, f, u, v] of [[A, p, 0, 0], [A, q, 1, 0], [B, q, 1, v1], [B, p, 0, v1]]) { P.push(e.x + f.x, e.y + f.y, e.z + f.z); N.push(nn.x, nn.y, nn.z); U.push(u, v); } I.push(o, o + 1, o + 2, o, o + 2, o + 3); }
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(N, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setIndex(I); if (PRIMS) this._sg = [A.clone(), B.clone(), w * .5, 0]; this.geo(mat, g); this._sg = null; return this;
  }
  // a needle over a dial that is part of a larger picture
  hand(n, x, y, z, r, ry, o) { liveOn(this, { live: n, lo: 0, hi: 1, white: 1, a0: 3.6, a1: 5.8, ...o }, new THREE.Matrix4().makeTranslation(x, y, z).multiply(new THREE.Matrix4().makeRotationY(ry)), r); return this; }
  // a small display, written by instruments.js
  screen(id, x, y, z, w, h, ry = 0) { liveOn(this, { live: 'screen', id, w, h }, new THREE.Matrix4().makeTranslation(x, y, z).multiply(new THREE.Matrix4().makeRotationY(ry)), 0); return this; }
  // a part that moves: f builds it round its own pivot; instruments.js turns PARTS[id].g
  part(id, x, y, z, f) { const q = new Batch('move'), g = new THREE.Group(), p = new THREE.Group(); f(q); p.name = 'slide'; p.big = /^(ru|el|w)/.test(id); p.matrixAutoUpdate = false; p.matrix.copy(this.top).multiply(new THREE.Matrix4().makeTranslation(x, y, z)); p.add(g); (this.moving ||= []).push([p, q, g]); if (PARTS[id]) console.warn('two moving parts named ' + id); PARTS[id] = { g, p }; return this; }
  build(parent, o = {}) { this.par = parent;
    for (const l of this.live || []) { l.parent = parent; LIVE.push(l); } this.live = null; for (const [p, q, g] of this.moving || []) { q.build(g); parent.add(p); } this.moving = null;
    const G = new THREE.Group(); G.name = this.name;
    const jobs = []; for (const k in this.parts) { if (!o.chunk) { jobs.push([k, this.parts[k]]); continue; } const c = {}; for (const g of this.parts[k]) { const p = g.attributes.position; let x = 0; for (let i = 0; i < p.count; i += Math.max(1, p.count >> 3)) x += p.getX(i); (c[Math.floor(x / Math.ceil(p.count / Math.max(1, p.count >> 3)) / o.chunk)] ||= []).push(g); } for (const i in c) jobs.push([k, c[i]]); }
    for (const [k, list] of jobs) {
      const g = mergeGeometries(list, false); if (!g) { console.error('merge', this.name, k); continue; }
      if (WUV[k]) { const p = g.attributes.position, n = g.attributes.normal, u = g.attributes.uv, s = 1 / WUV[k]; for (let i = 0; i < p.count; i++) { const X = Math.abs(n.getX(i)), Y = Math.abs(n.getY(i)), Z = Math.abs(n.getZ(i)); Y >= X && Y >= Z ? u.setXY(i, p.getX(i) * s, p.getZ(i) * s) : X > Z ? u.setXY(i, p.getZ(i) * s, p.getY(i) * s) : u.setXY(i, p.getX(i) * s, p.getY(i) * s); } }
      const m = new THREE.Mesh(g, o.mats?.[k] || M[k]); m.name = this.name + ':' + k; const tr = M[k].transparent; m.castShadow = o.cast !== false && !tr; m.receiveShadow = !tr; if (tr) m.renderOrder = 5; G.add(m);
    }
    this.parts = {}; parent.add(G); return G;
  }
}

/* ---------- where you can walk ---------- */
export const floors = [], solids = [], lamps = [], links = [];
// floor: x0..x1, z0..z1 at height y (number or function of x, z). Ship heights are given from the axis.
export const floor = (x0, x1, z0, z1, y, ship = true) => floors.push({ x0, x1, z0, z1, y: typeof y == 'function' ? (ship ? (x, z) => y(x, z) + Y0 : y) : (() => { const v = y + (ship ? Y0 : 0); return () => v; })() });
export const solid = (x0, x1, z0, z1, y0, y1, ship = true) => solids.push([Math.min(x0, x1), Math.max(x0, x1), Math.min(z0, z1), Math.max(z0, z1), y0 + (ship ? Y0 : 0), y1 + (ship ? Y0 : 0)]);
export const lamp = (x, y, z, color = '#ffe6b0', power = 9, dist = 9, ship = true) => lamps.push({ p: new THREE.Vector3(x, y + (ship ? Y0 : 0), z), c: new THREE.Color(color), i: power * (ship ? .62 : 1), d: dist });
// a sloping gangway between two points, any direction
export const ramp = (a, b, w) => { const dx = b[0] - a[0], dz = b[2] - a[2], L = Math.hypot(dx, dz), e = .12; floor(Math.min(a[0], b[0]) - w, Math.max(a[0], b[0]) + w, Math.min(a[2], b[2]) - w, Math.max(a[2], b[2]) + w, (x, z) => { const u = ((x - a[0]) * dx + (z - a[2]) * dz) / L, v = ((z - a[2]) * dx - (x - a[0]) * dz) / L; return u < -e || u > L + e || Math.abs(v) > w / 2 ? NaN : a[1] + (b[1] - a[1]) * Math.min(1, Math.max(0, u / L)); }); };
// a wall along x (at z) or along z (at x) with doors [{at, w, h}], as boxes with colliders
export function wall(b, mat, axis, at, from, to, y0, y1, doors = [], th = .05, trim = 'alu') {
  let c = from; const ds = [...doors].sort((p, q) => p.at - q.at);
  const put = (a, e, lo, hi) => { if (e - a < .01) return; const m = (a + e) / 2, l = e - a; axis == 'x' ? b.box(mat, m, (lo + hi) / 2, at, l, hi - lo, th) : b.box(mat, at, (lo + hi) / 2, m, th, hi - lo, l); if (lo < y0 + 1) axis == 'x' ? solid(a, e, at - th / 2, at + th / 2, lo, hi) : solid(at - th / 2, at + th / 2, a, e, lo, hi); };
  for (const d of ds) { const w = d.w || .7, h = d.h || 1.95; put(c, d.at - w / 2, y0, y1); put(d.at - w / 2, d.at + w / 2, y0 + h, y1); c = d.at + w / 2;
    if (trim) for (const s of [-1, 1]) axis == 'x' ? b.box(trim, d.at + s * w / 2, y0 + h / 2, at, .03, h, th + .03) : b.box(trim, at, y0 + h / 2, d.at + s * w / 2, th + .03, h, .03); }
  put(c, to, y0, y1);
}
