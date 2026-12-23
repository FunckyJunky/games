// Skin, lattice frame, gas cells, axial walkway, fins and engine cars.
import { THREE, wearOn, TAIL, NOSE, RINGS, DECK, R, corner, onHull, hw, keelY, Batch, M, T, tex, canvas, floor, lamp, D2R, Y0, rnd, cell, solid } from './core.js';
const V = (x, y, z) => new THREE.Vector3(x, y, z);

// every ring: 15 main ones and two lighter ones between each pair
export const FRAMES = (() => { const all = [TAIL + 1.2, 8, 14], b = [...RINGS, 244.5]; for (let i = 0; i < b.length - 1; i++) { const n = i == b.length - 2 ? 3 : 3; for (let k = 0; k < n; k++) all.push(b[i] + (b[i + 1] - b[i]) * k / n); } all.push(244.5); return all; })();
const winFacet = k => k == 3 || k == 31 || k == 1 || k == 33; // facets 35-45 deg (A deck) and 15-25 deg (B deck), both sides

const LAD = [62, 123.5, 188]; // rings with a ladder from the keel to the axial walkway
const hwA = x => hw(x, DECK.A);
// hatches for the two boarding stairs, let into the belly
export const HATCH = [173.12, 174.04, .62, 3.1];
// and one for the ladder between the keel and the steering station in the lower fin
export const HATCH2 = [33.76, 34.6, .44];
export function buildSkin(ship) {
  if (!M.skinIn.userData.wear) wearOn(M.skinIn, .15, .2, 0); for (const m of [M.skin, M.skinIn]) { const base = m.onBeforeCompile, key = m.customProgramCacheKey(); m.onBeforeCompile = (sh, r) => { base(sh, r); sh.fragmentShader = sh.fragmentShader.replace('#include <map_fragment>', `if(vWp.y<4.&&vWp.x>${HATCH[0]}&&vWp.x<${HATCH[1]}&&abs(vWp.z)>${HATCH[2]}&&abs(vWp.z)<${HATCH[3]}||vWp.y<16.&&vWp.x>${HATCH2[0]}&&vWp.x<${HATCH2[1]}&&abs(vWp.z)<${HATCH2[2]})discard;\n#include <map_fragment>`); }; m.customProgramCacheKey = () => key + 'hatch'; }
  const X = [TAIL, ...FRAMES, 245.9, 246.6, NOSE], P = [], N = [], U = [], C = [], I = [];
  // finer steps in the ends, so the curve of the nose is smooth
  const xs = []; for (let i = 0; i < X.length - 1; i++) { const n = X[i] > 218 || X[i] < 33 ? 3 : 1; for (let k = 0; k < n; k++) xs.push(X[i] + (X[i + 1] - X[i]) * k / n); } xs.push(NOSE);
  for (let k = 0; k < 36; k++) for (let i = 0; i < xs.length - 1; i++) {
    const a = xs[i], b = xs[i + 1]; if (winFacet(k) && a > 172.9 && b < 188.1) continue; const dr = PODS.find(p => p.gx > a && p.gx < b && k == (p.s > 0 ? p.k : 34 - p.k)); if (dr) { doorPanel(dr, a, b, k); continue; }
    const q = [corner(a, k), corner(b, k), corner(b, k + 1), corner(a, k + 1)], o = P.length / 3;
    const n = q[1].clone().sub(q[0]).add(q[2].clone().sub(q[3])).cross(q[3].clone().sub(q[0]).add(q[2].clone().sub(q[1]))).normalize().negate();
    const mid = V(0, q[0].y + q[2].y, q[0].z + q[2].z); if (n.dot(mid) < 0) n.negate();
    q.forEach((p, j) => { const xx = j == 0 || j == 3 ? a : b, r = V(0, p.y, p.z).normalize(), sl = (R(xx - .4) - R(xx + .4)) / .8, s = r.clone().setX(Math.max(-4, Math.min(4, sl))).normalize().lerp(n, .55).normalize(); P.push(p.x, p.y, p.z); N.push(s.x, s.y, s.z);
      U.push(j < 2 ? 0 : 1, xx / 5); const up = (p.y / 20 + 1) / 2, d = .82 + .13 * up + .05 * Math.sin(k * 7.3 + Math.floor(a / 15) * 3.1); C.push(d, d, d * 1.005); });
    I.push(o, o + 2, o + 1, o, o + 3, o + 2);
  }
  function doorPanel(q, a, b, k) { const lo = q.s > 0 ? k : k + 1, hi = q.s > 0 ? k + 1 : k, at = (x, t) => corner(x, lo).lerp(corner(x, hi), t), x0 = q.gx - .46, x1 = q.gx + .46; for (const [xa, xb, ta, tb] of [[a, x0, 0, 1], [x1, b, 0, 1], [x0, x1, 0, q.t0], [x0, x1, q.t1, 1]]) { const p = [at(xa, ta), at(xb, ta), at(xb, tb), at(xa, tb)], o = P.length / 3, n = p[0].clone().add(p[2]).setX(0).normalize(); p.forEach((e, j) => { P.push(e.x, e.y, e.z); N.push(n.x, n.y, n.z); U.push(j < 2 ? ta : tb, e.x / 5); C.push(.93, .93, .93); }); I.push(o, o + 1, o + 2, o, o + 2, o + 3); } }
  const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(N, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setAttribute('color', new THREE.Float32BufferAttribute(C, 3)); g.setIndex(I);
  // make sure every triangle faces outwards
  { const p = g.attributes.position, ix = g.index, A = V(), B = V(), D = V(); for (let i = 0; i < ix.count; i += 3) { const a = ix.getX(i), b = ix.getX(i + 1), c = ix.getX(i + 2); A.fromBufferAttribute(p, a); B.fromBufferAttribute(p, b).sub(A); D.fromBufferAttribute(p, c).sub(A); if (B.cross(D).dot(V(0, A.y, A.z)) < 0) { ix.setX(i + 1, c); ix.setX(i + 2, b); } } }
  const G = new THREE.Group(); G.name = 'skin'; ship.add(G);
  const m = new THREE.Mesh(g, M.skin); m.castShadow = m.receiveShadow = true; G.add(m); const mi = new THREE.Mesh(g, M.skinIn); G.add(mi);

  // window bands of the passenger decks: glass, bars and the cloth round them. t runs up the facet.
  const b36 = new Batch('bars36'), b = new Batch('bands'), bi = new Batch('bandsIn');
  for (const [k, t0, t1, rows, cream] of [[3, .27, .84, 2, 1], [31, .27, .84, 2, 1], [1, .1, .52, 1, 0], [33, .1, .52, 1, 0]]) {
    const right = k < 18, P = (x, t, off = 0) => { const A = corner(x, right ? k : k + 1, off), B = corner(x, right ? k + 1 : k, off); return A.lerp(B, t); };
    const sheet = (xa, xb, a, c) => { const cr = cream ? (c <= t0 ? 'dado' : 'fabric') : 'greyW'; const o = [P(xa, a), P(xb, a), P(xb, c), P(xa, c)], D = cream ? -.5 : -.3, q = [P(xa, a, D), P(xb, a, D), P(xb, c, D), P(xa, c, D)]; right ? (b.quad('podskin', ...o), bi.quad(cr, q[0], q[1], q[2], q[3])) : (b.quad('podskin', o[1], o[0], o[3], o[2]), bi.quad(cr, q[1], q[0], q[3], q[2])); };
    const F = [173, 178, 183, 188]; // three groups, as in the photograph of passengers at the windows
    for (let i = 0; i < 3; i++) for (const [a, c] of [[0, t0], [t1, 1]]) sheet(F[i], F[i + 1], a, c);
    if (cream) for (let i = 0; i < 3; i++) { const e = x => P(x, .01, -.56), fl = x => [x, DECK.A - .02, (right ? 1 : -1) * Math.min(Math.abs(e(x).z), Math.abs(P(x, 0).z), hwA(x) - .07)]; bi.quad('dado', P(F[i], .06, -.5), P(F[i + 1], .06, -.5), e(F[i + 1]), e(F[i])); bi.quad('dado', e(F[i]), e(F[i + 1]), fl(F[i + 1]), fl(F[i])); }
    else for (let i = 0; i < 3; i++) { const z = (right ? 1 : -1) * DECK.Bz; bi.quad('greyW', [F[i], DECK.B - .03, z], [F[i + 1], DECK.B - .03, z], P(F[i + 1], .03, -.32), P(F[i], .03, -.32)); }
    for (let i = 0; i < 3; i++) { const a = F[i] + .32, e = F[i + 1] - .32; sheet(F[i], a, t0, t1); sheet(e, F[i + 1], t0, t1);
      for (const t of [t0, t1]) bi.quad(cream ? 'fabric' : 'greyW', P(a, t), P(e, t), P(e, t, cream ? -.5 : -.3), P(a, t, cream ? -.5 : -.3)); for (const x of [a, e]) bi.quad(cream ? 'fabric' : 'greyW', P(x, t0), P(x, t1), P(x, t1, cream ? -.5 : -.3), P(x, t0, cream ? -.5 : -.3));
      const n = 5, inw = V(0, -P((a + e) / 2, .5).y, -P((a + e) / 2, .5).z).normalize(); if (cream) { for (let c = 0; c < n; c++) { const x = a + (e - a) * c / n, y = a + (e - a) * (c + 1) / n; b.pane([P(x, t0), P(y, t0), P(y, t1), P(x, t1)], inw, { m: .045, r: .1, th: .07, riv: .14 }); } for (let c = 0; c <= n; c++) { const x = a + (e - a) * c / n; b.quad('gm', P(x, t0, -.06), P(x, t1, -.06), P(x, t1, -.16), P(x, t0, -.16)); } b36.rod('alu', P(a, (t0 + t1) / 2), P(e, (t0 + t1) / 2), .024, 4);
        b.rod('cast', P(a - .2, t0 + .07, -.62), P(e + .2, t0 + .07, -.62), .021, 10); for (const u of [.08, .5, .92]) b.path('cast', [P(a + (e - a) * u, t0 + .07, -.62), P(a + (e - a) * u, t0 + .01, -.6), P(a + (e - a) * u, t0 - .02, -.52)], .014, 7); }
      else for (let c = 0; c < n; c++) { const x = a + (e - a) * c / n, y = a + (e - a) * (c + 1) / n; b.pane([P(x, t0), P(y, t0), P(y, t1), P(x, t1)], inw, { m: .05, r: .1, th: .06, riv: .14 }); } }
  }
  b.build(G); bi.build(G, { cast: false }); G.userData.b36 = b36.build(G);

  // nose cone with the mooring spindle, and the bow's little windows
  const nb = new Batch('nose'); nb.rod('steel', [246.4, 0, 0], [247.9, 0, 0], .2, 10, .11); nb.sph('steel', 248, 0, 0, .24); for (const z of [-1, 1]) nb.torus('steel', 246.6, 0, 0, .55, .05, 'x', 18);
  for (let k = 0; k < 5; k++) for (const s of [-1, 1]) { const p = onHull(239 - k * .9, s * 62, .02), q = onHull(238.3 - k * .9, s * 62, .02), p2 = onHull(239 - k * .9, s * 72, .02), q2 = onHull(238.3 - k * .9, s * 72, .02); s > 0 ? nb.quad('dark', p, q, q2, p2) : nb.quad('dark', q, p, p2, q2); }
  nb.sph('glassO', 2.1, 0, 0, .35); nb.build(G);

  // air shafts' hoods along the top
  const hb = new Batch('hoods'); for (const x of RINGS.slice(1, -1)) { const r = R(x); hb.box('podskin', x, r - .1, 0, 1.3, .7, 1.1, 0, 0, .06); hb.box('dark', x - .66, r + .02, 0, .02, .36, .8); } hb.build(G);
  return G;
}

// painted letters that lie on the hull
export async function buildLetters(ship) {
  try { await Promise.all([document.fonts.load('200px Fraktur'), document.fonts.load('600 200px Jost')]); } catch { }
  const G = new THREE.Group(); G.name = 'letters';
  const put = (text, font, color, x0, x1, a0, a1, w, h, size) => {
    const t = tex(w, h, g => { g.clearRect(0, 0, w, h); g.fillStyle = color; g.font = font; g.textAlign = 'center'; g.textBaseline = 'middle'; const m = g.measureText(text).width; g.translate(w / 2, h / 2); g.scale(Math.min(1, w * .96 / m), 1); g.fillText(text, 0, size || 0); }, { repeat: false });
    const mat = new THREE.MeshStandardMaterial({ map: t, transparent: true, alphaTest: .35, roughness: .6, metalness: .1, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2 });
    for (const s of [-1, 1]) { const nx = 24, na = 8, P = [], N = [], U = [], I = []; for (let i = 0; i <= nx; i++) for (let j = 0; j <= na; j++) { const x = x0 + (x1 - x0) * i / nx, a = a0 + (a1 - a0) * j / na, p = onHull(x, s * a, .03); P.push(p.x, p.y, p.z); const n = V((R(x - 1) - R(x + 1)) / 2, p.y, p.z); const l = Math.hypot(p.y, p.z); n.y /= l; n.z /= l; n.normalize(); N.push(n.x, n.y, n.z); U.push(s > 0 ? i / nx : 1 - i / nx, j / na); }
      for (let i = 0; i < nx; i++) for (let j = 0; j < na; j++) { const a = i * (na + 1) + j, b = a + na + 1; s > 0 ? I.push(a, b, b + 1, a, b + 1, a + 1) : I.push(a, b + 1, b, a, a + 1, b + 1); }
      const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(N, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setIndex(I); const m = new THREE.Mesh(g, mat); m.receiveShadow = true; G.add(m); }
  };
  put('Hindenburg', '210px Fraktur', '#a3171b', 203.5, 217.5, 74, 84.5, 1024, 256, 8);
  put('D-LZ129', '600 230px Jost', '#17191c', 111, 131, 66, 78, 1024, 220, 12);
  ship.add(G); return G;
}

export function buildFrame(ship) {
  const b = new Batch('frame'), lines = [], L = (a, c) => { // no wire through the keel walkway or through the passenger decks
    for (let i = 0; i <= 60; i++) { const t = i / 60, x = a.x + (c.x - a.x) * t, y = a.y + (c.y - a.y) * t, z = Math.abs(a.z + (c.z - a.z) * t), k = y - keelY(x); if (z < 1.5 && k > -.35 && k < 2.72 || PODS.some(q => Math.abs(x - q.gx) < .8 && z > 1 && z < q.dz + 2 && Math.abs(y - keelY(x) - (q.yd - keelY(x)) * Math.min(1, z / q.dz) - 1) < 1.4) || x > 172.9 && x < 188.15 && z < 13.2 && y > -19.6 && y < DECK.Atop + .2) return; } lines.push(a.x, a.y, a.z, c.x, c.y, c.z); }, main = new Set(RINGS), OFF = -.3;
  const inDeck = (x, k) => x > 173.2 && x < 187.8 && (k % 36 <= 5 || k % 36 >= 32);
  for (let k = 0; k < 36; k++) for (let i = 0; i < FRAMES.length - 1; i++) { const a = FRAMES[i], c = FRAMES[i + 1]; if (R(a) < 1.6 && k % 3) continue; if (winFacet(k % 36) && a > 172.9 && c < 188.1 && 0) continue; { const cut = (k % 36 == 0 || k % 36 == 35) && a > 172.9 && a < 173.1; b.girder('girder', corner(cut ? 174.22 : a, k, OFF), corner(c, k, OFF), .26, V(0, 1, 0).applyAxisAngle(V(1, 0, 0), 0)); } }
  for (const k of [34, 35, 36]) b.girder('girder', corner(174.22, k, OFF), corner(174.22, k + 1, OFF), .24);
  for (const s of [-1, 1]) { const [x0, x1, z0, z1] = HATCH, P = (x, z) => { const a = Math.asin(z / R(x)) / D2R; return onHull(x, s * a, -.01); }; for (const x of [x0, x1]) { const q = Array.from({ length: 7 }, (_, i) => P(x, z0 + (z1 - z0) * i / 6)); b.path('alu', q, .03, 8); } for (const z of [z0, z1]) b.rod('alu', P(x0, z), P(x1, z), .03, 8); }
  for (const x of FRAMES) {
    const r = R(x); if (r < 1) continue;
    if (!main.has(x)) { for (let k = 0; k < 36; k++) if (!inDeck(x, k)) b.girder('girder', corner(x, k, OFF - .1), corner(x, k + 1, OFF - .1), .24, V(1, 0, 0)); continue; }
    // main ring: a ring-shaped truss, 1.7 m deep, wire-braced to the axial walkway
    const d = Math.min(1.75, r * .16);
    for (let k = 0; k < 36; k++) { if ((x == 173 || x == 188) && (k <= 5 || k >= 31)) { b.girder('girder', corner(x, k, OFF - .1), corner(x, k + 1, OFF - .1), .3, V(1, 0, 0)); continue; }
      const a = corner(x, k, OFF - .1), c = corner(x, k + 1, OFF - .1), m = (k + .5) * 10 + 5, i0 = V(x, -Math.cos((m - 10) * D2R) * (r - d), Math.sin((m - 10) * D2R) * (r - d)), i1 = V(x, -Math.cos(m * D2R) * (r - d), Math.sin(m * D2R) * (r - d));
      b.girder('girder', a, c, .36, V(1, 0, 0)); if (k <= 1 || k >= 34) continue; b.girder('girder', i0, i1, .3, V(1, 0, 0)); b.girder('girder', a, i1, .2, V(1, 0, 0)); b.girder('girder', i1, c, .2, V(1, 0, 0)); L(i1, V(x, -Math.cos(m * D2R) * 2.02, Math.sin(m * D2R) * 2.02)); if (k % 2 == 0) { const q = m + 90; L(i1, V(x, -Math.cos(q * D2R) * (r - d), Math.sin(q * D2R) * (r - d))); } }
  }
  // diagonal shear wires in the panels
  for (let i = 3; i < FRAMES.length - 1; i++) for (let k = 0; k < 36; k++) { if (inDeck(FRAMES[i] + 1, k)) continue; L(corner(FRAMES[i], k, -.12), corner(FRAMES[i + 1], k + 1, -.12)); L(corner(FRAMES[i], k + 1, -.12), corner(FRAMES[i + 1], k, -.12)); }
  // keel: a triangular tunnel over the walkway
  const kx = []; for (let x = 24; x < 232; x += 3.75) if (x < 172 || x > 189) kx.push(x);
  const kt = x => keelY(x) + 2.75; let p = null;
  for (const x of kx) { const top = V(x, kt(x), 0), rr = R(x), y0 = keelY(x) - .35, z0 = Math.min(6.2, rr * .42), l = V(x, onHull(x, 18).y + .35, -onHull(x, 18).z), r2 = V(x, l.y, -l.z);
    { const a = V(x, top.y - .12, -3.6), c = V(x, top.y - .12, 3.6); b.girder('girder', l, a, .22, V(1, 0, 0)); b.girder('girder', a, c, .22, V(1, 0, 0)); b.girder('girder', c, r2, .22, V(1, 0, 0)); } b.girder('girder', V(x, y0, -.6), V(x, y0, .6), .16, V(1, 0, 0)); b.rod('blue', [x, y0, -.55], l, .035, 4); b.rod('blue', [x, y0, .55], r2, .035, 4);
    if (p != null && x - p < 5) { b.girder('girder', V(p, kt(p), 0), top, .3); } p = x; }
  // axial walkway: punched deck, chain rails, drilled hoops, caged lamps
  const chain = (p, q) => { const d = Math.hypot(q[0] - p[0], q[1] - p[1], q[2] - p[2]), n = d / .075, w = .017; b.quad('chain', [p[0], p[1] - w, p[2]], [p[0], p[1] + w, p[2]], [q[0], q[1] + w, q[2]], [q[0], q[1] - w, q[2]], [0, 0, 1, n]); b.quad('chain', [p[0], p[1], p[2] - w], [p[0], p[1], p[2] + w], [q[0], q[1], q[2] + w], [q[0], q[1], q[2] - w], [0, .5, 1, n + .5]); };
  const hoop = x => { const n = 36, P = (k, r) => { const a = k / n * Math.PI * 2; return [-Math.cos(a) * r, Math.sin(a) * r]; }; for (let k = 0; k < n; k++) { const [a, c, d, e] = [P(k, 2.08), P(k + 1, 2.08), P(k + 1, 1.86), P(k, 1.86)]; for (const o of [-.04, .04]) b.quad('drill', [x + o, ...e], [x + o, ...a], [x + o, ...c], [x + o, ...d], [0, k * 1.6, 1, k * 1.6 + 1.6]); b.quad('alu', [x - .04, ...e], [x - .04, ...d], [x + .04, ...d], [x + .04, ...e]); } };
  for (let i = 0; i < RINGS.length - 1; i++) { const a = RINGS[i], c = RINGS[i + 1]; for (const [y, z] of [[-1.05, -.45], [-1.05, .45], [1.78, -.5], [1.78, .5]]) b.girder('girder', V(a, y, z), V(c, y, z), .2);
    for (const s of [-1, 1]) { b.rod('alu', [a, 1.42, s * .95], [c, 1.42, s * .95], .17, 14); for (let x = a; x < c; x += .6) b.torus('steel', x, 1.42, s * .95, .173, .008, 'x', 16); b.rod('alu', [a, -1.15, s * 1.25], [c, -1.15, s * 1.25], .12, 12); }
    for (let x = a; x < c - 1; x += 2.5) for (const s of [-1, 1]) { const e = Math.min(c, x + 2.5), q = 1.9; for (const [f, g2] of [[-.62, .62], [.62, -.62]]) b.rod('steel', [x, Math.sin(f) * q, s * Math.cos(f) * q], [e, Math.sin(g2) * q, s * Math.cos(g2) * q], .008, 4); b.sph('lamp', x + 1.25, 1.62, 0, .05, 1.5, 8); b.cyl('steel', x + 1.25, 1.72, 0, .05, .07, 10); } for (let x = a; x < c; x += 2.5) { hoop(x); for (const s of [-1, 1]) { b.rod('alu', [x + .2, -.95, s * .4], [x + .2, .02, s * .4], .021, 8); b.sph('alu', x + .2, .03, s * .4, .025, 1, 6); const e = Math.min(c, x + 2.5) + .2, gate = s > 0 && x == a && LAD.includes(a) ? 1.3 : .2; if (gate > 1) { b.rod('alu', [x + gate, -.95, s * .4], [x + gate, .02, s * .4], .021, 8); b.sph('alu', x + gate, .03, s * .4, .025, 1, 6); } for (const [y, dp] of [[0, .13], [-.45, .11]]) { let p = null; for (let i = 0; i <= 6; i++) { const t = i / 6, q = [x + gate + (e - x - gate) * t, y - dp * 4 * t * (1 - t), s * .4]; if (p) chain(p, q); p = q; } } } if (Math.round((x - a) / 2.5) % 2 == 0) for (const s of [-1, 1]) { b.sph('lamp', x, .5, s * 1.6, .045, 1.3, 8); b.cyl('brass', x, .585, s * 1.6, .035, .05, 8); for (let i = 0; i < 6; i++) { const an = i * 1.047; b.path('brass', [[x, .58, s * 1.6], [x + Math.cos(an) * .065, .5, s * 1.6 + Math.sin(an) * .065], [x, .41, s * 1.6]], .004, 3); } } }
    b.box('perf', (a + c) / 2, -.93, 0, c - a, .012, .6); for (const s of [-1, 1]) { b.box('alu', (a + c) / 2, -.9, s * .31, c - a, .09, .015); if (s < 0) for (let i = 0; i < 4; i++) b.rod(['alu', 'greyM', 'brass', 'steel'][i], [a, -1.12 - i * .012, s * (.52 + i * .075)], [c, -1.12 - i * .012, s * (.52 + i * .075)], .014 + i * .004, 5); } }
  // both ends: blank flanges on the shafts, a rail across
  for (const [x, d] of [[RINGS[0], -1], [RINGS[14], 1]]) { for (const s of [-1, 1]) for (const [y, z, r] of [[1.42, .95, .17], [-1.15, 1.25, .12]]) { b.rod('cast', [x, y, s * z], [x + d * .03, y, s * z], r + .05, 24); b.rod('cast', [x + d * .03, y, s * z], [x + d * .06, y, s * z], r * .6, 18); for (let i = 0; i < 10; i++) { const a = i * .628; b.rod('chrome', [x + d * .03, y + Math.cos(a) * (r + .028), s * z + Math.sin(a) * (r + .028)], [x + d * .045, y + Math.cos(a) * (r + .028), s * z + Math.sin(a) * (r + .028)], .011, 6); } }
    for (const y of [0, -.45]) b.rod('alu', [x, y, -.4], [x, y, .4], .018, 8); for (const s of [-1, 1]) b.rod('alu', [x, -.95, s * .4], [x, .02, s * .4], .021, 8); hoop(x); }
  floor(RINGS[0] + .12, RINGS[14] - .12, -.3, .3, -.92);
  for (let x = 24; x < 232; x += 9) lamp(x, 1.2, 0, '#ffd092', 3, 10);
  
  // ladders at rings 62, 123.5 and 188
  for (const x of LAD) { const X = x + .5, Z = .8, y0 = keelY(X) - (x == 188 ? .1 : 0), yt = -.93, zo = 1.12, x1 = x + 1.3; for (const s of [-1, 1]) { b.tube('alu', [[X, y0, Z + s * .22], [X, -3, Z + s * .22], [X, yt + .8, Z + s * .22], [X - .06, yt + 1.0, Z + s * .22], [X - .2, yt + 1.05, Z + s * .22]], .024, 10, 60); } for (let y = y0 + .3; y < yt + .75; y += .3) b.rod('alu', [X, y, Z - .22], [X, y, Z + .22], .015, 8);
    // landing at the top: framed opening beside the walkway, railed on the open sides; a board at the foot
    for (const [p, q] of [[[x + .2, .33], [x + .2, zo]], [[x + .2, zo], [x1, zo]], [[x1, zo], [x1, .33]]]) { b.box('alu', (p[0] + q[0]) / 2, yt - .03, (p[1] + q[1]) / 2, Math.abs(p[0] - q[0]) + .05, .07, Math.abs(p[1] - q[1]) + .05); for (const y of [0, -.45]) b.rod('alu', [p[0], y, p[1] < .4 ? .4 : p[1]], [q[0], y, q[1] < .4 ? .4 : q[1]], .016, 8); } for (const xx of [x + .2, x1]) b.rod('alu', [xx, yt, zo], [xx, .02, zo], .021, 8); b.box('perf', x + .33, yt, (zo + .3) / 2, .24, .012, zo - .3);
    b.box('plank', x + .75, y0 - .03, .8, 1.3, .05, .72); for (const q of [.3, .65]) lamp(x + .9, y0 + (yt - y0) * q, .2, '#ffdca0', 4, 9); }
  const G = b.build(ship, { cast: true, chunk: 24 }); G.name = 'frame';
  const lg = new THREE.BufferGeometry(); lg.setAttribute('position', new THREE.Float32BufferAttribute(lines, 3)); const lm = new THREE.LineSegments(lg, M.wire = new THREE.LineBasicMaterial({ color: '#aeb9c2', transparent: true, opacity: .42 })); G.add(lm);
  return G;
}

export function buildCells(ship) {
  const G = new THREE.Group(); G.name = 'cells'; ship.add(G); const ends = [3.5, ...RINGS, 244.6];
  for (let c = 0; c < 16; c++) {
    const sh = c == 0 || c == 15 ? .08 : 2.2, a = ends[c] + ([92, 140].includes(ends[c]) ? 2.1 : LAD.includes(ends[c]) ? 1.62 : .5), e = ends[c + 1] - .5, nx = 14, na = 72, P = [], U = [], I = [];
    const lim = (x, th, r) => { // the cells rest on the keel tunnel and on the roof of the passenger decks
      const cy = -Math.cos(th), sz = Math.abs(Math.sin(th)); if (cy >= 0) return r;
      let y0 = keelY(x) + 3.0, s = .62, w = 0; const inD = e > 173.2 && a < 187.8; if (inD) { y0 = DECK.Atop + .45; s = 0; }
      // plane y = y0 - s*z
      if (y0 > -1.5) return r; const t = y0 / cy; if (inD || t * sz < 3.55) return Math.min(r, t); const d = cy + .9 * sz, u = (y0 + 3.2) / d; return d < 0 && u > 0 ? Math.min(r, u) : r; };
    for (let i = 0; i <= nx; i++) { const f = i / nx, x = a + (e - a) * f, bulge = Math.pow(Math.sin(Math.PI * Math.min(1, Math.max(0, f)) ), .16); for (let j = 0; j <= na; j++) { const th = j / na * Math.PI * 2, r = Math.max(.2, (R(x) - .62 - (RINGS.includes(ends[c]) ? 0 : 0)) * (i == 0 || i == nx ? .93 : Math.min(1, .93 + .07 * bulge))), pf = Math.abs((j % 2)) * 0; const q = lim(x, th, r); P.push(x, -Math.cos(th) * q, Math.sin(th) * q); U.push(j / na * 14, x / 3.2); } }
    for (let i = 0; i < nx; i++) for (let j = 0; j < na; j++) { const p = i * (na + 1) + j, q = p + na + 1; I.push(p, p + 1, q, p + 1, q + 1, q); }
    // end walls, from the rim in to the axial walkway's shaft
    for (const [ix, x, s] of [[0, a, 1], [nx, e, -1]]) { const o = P.length / 3, rg = 5; for (let r = 0; r <= rg; r++) for (let j = 0; j <= na; j++) { const k = (ix * (na + 1) + j) * 3, f = r / rg, y = P[k + 1], z = P[k + 2], l = Math.hypot(y, z) || 1, rr = l + (sh - l) * f, bu = Math.sin(f * Math.PI) * .16 * s; P.push(x - bu, y / l * rr, z / l * rr); U.push(z / l * rr / 3.2, y / l * rr / 3.2); }
      for (let r = 0; r < rg; r++) for (let j = 0; j < na; j++) { const p = o + r * (na + 1) + j, q = p + na + 1; s > 0 ? I.push(p, q, p + 1, p + 1, q, q + 1) : I.push(p, p + 1, q, p + 1, q + 1, q); } }
    // the shaft round the walkway
    { const o = P.length / 3; for (let i = 0; i <= 1; i++) for (let j = 0; j <= 24; j++) { const th = j / 24 * Math.PI * 2; P.push(i ? e : a, -Math.cos(th) * sh, Math.sin(th) * sh); U.push(j / 24 * 4.3, (i ? e : a) / 3.2); } for (let j = 0; j < 24; j++) { const p = o + j, q = p + 25; I.push(p, q, p + 1, p + 1, q, q + 1); } }
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setIndex(I); g.computeVertexNormals(); const m = new THREE.Mesh(g, M.cell); m.castShadow = m.receiveShadow = true; m.userData.cell = c + 1; G.add(m);
  }
  return G;
}

/* ---------- fins ---------- */
// outline from the drawing: leading edge leaves the hull at 52, the tip runs 37 -> 16, the movable part is behind 25
const lead = h => { const t = Math.min(1, Math.max(0, h)); return 53 - 16.5 * (1 - Math.sqrt(Math.max(0, 1 - Math.pow(t, 2.1)))) - 1.5 * t; };
// half thickness of the lower fin at x, h metres under the axis
export const finHalf = (x, h) => { const h0 = R(x) * .985, v = Math.min(1, Math.max(0, (h - h0) / (20.9 - h0))), c = 1.75 - 1.45 * v, f = Math.min(1, Math.max(0, (x - 14) / 38)); return c * Math.pow(Math.max(0, Math.sin(Math.PI * Math.pow(f, .62))), .55) + .06; };
export function buildFins(ship) {
  const G = new THREE.Group(); G.name = 'fins'; ship.add(G); const hinges = [];
  const TIP = { up: 21.7, down: 20.9, side: 23.3 }, HX = 25.2;
  const wing = (dir, tip) => { // dir: function (x, h, t) -> world point; h from the axis, t = side offset
    const th = (x, v) => { const root = 1.75, tp = .3, c = root + (tp - root) * v, f = (x - 14) / 38; return c * Math.pow(Math.max(0, Math.sin(Math.PI * Math.pow(Math.min(1, Math.max(0, f)), .62))), .55) + .06; };
    const surf = (x0f, x1f, nx, h0f) => { const nv = 9, P = [], U = [], C = [], I = []; for (const s of [-1, 1]) { const o = P.length / 3; for (let i = 0; i <= nx; i++) for (let j = 0; j <= nv; j++) { const v = j / nv, xA = x0f(v), xB = x1f(v), x = xA + (xB - xA) * i / nx, h0 = h0f(x), h = h0 + (tip - h0) * v, p = dir(x, Math.max(h, 0), s * th(x, v)); P.push(p.x, p.y, p.z); U.push(h / 2.3, x / 3.3); const d = .9 + .04 * Math.sin(i * 5 + j * 3); C.push(d, d, d); }
        for (let i = 0; i < nx; i++) for (let j = 0; j < nv; j++) { const p = o + i * (nv + 1) + j, q = p + nv + 1; I.push(p, q, p + 1, p + 1, q, q + 1); } }
      // close the edges (tip, front, back)
      const n1 = (nx + 1) * (nv + 1), edge = (f, n) => { for (let i = 0; i < n; i++) { const a = f(i), b = f(i + 1); I.push(a, b, a + n1, b, b + n1, a + n1); } }; edge(i => i * (nv + 1) + nv, nx); edge(j => j, nv); edge(j => nx * (nv + 1) + j, nv);
      const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setAttribute('color', new THREE.Float32BufferAttribute(C, 3)); g.setIndex(I); g.computeVertexNormals(); return g; };
    const hull = x => R(x) * .985;
    const fixed = surf(v => HX, v => lead(v * .999), 16, hull), mov = surf(v => 15.6 - 1.6 * (1 - v), v => HX - .16, 8, x => Math.max(hull(x) + .5, 7.2));
    const m = new THREE.Mesh(fixed, M.finskin); m.castShadow = m.receiveShadow = true; G.add(m);
    const h = new THREE.Group(), m2 = new THREE.Mesh(mov, M.finskin); m2.castShadow = m2.receiveShadow = true; const pv = dir(HX, 12, 0); h.position.copy(pv); m2.position.copy(pv).negate(); h.add(m2); G.add(h); hinges.push(h);
    const b = new Batch('hinge'); for (let i = 0; i < 5; i++) { const y = 9 + (tip - 10.5) * i / 4; for (const s of [-1, 1]) b.rod('steel', dir(HX + .5, y, s * .62), dir(HX - .7, y, s * .55), .07, 5); }
    b.build(G);
    // girders inside: spars and ribs, seen when the cloth is off
    for (const x of [16.5, 20, 25, 29, 33.5, 38, 43, 47.5]) { const h0 = R(x) * .97; let v1 = 1; while (v1 > .05 && lead(v1) < x) v1 -= .02; const h1 = h0 + (tip - h0) * v1; if (h1 - h0 < .8) continue; const t = h => th(x, Math.min(1, (h - h0) / (tip - h0))) * .86; for (const s of [-1, 1]) ff.girder('girder', dir(x, h0, s * t(h0)), dir(x, h1, s * t(h1)), .28); const n = Math.max(1, Math.round((h1 - h0) / 2.6)); for (let i = 0; i <= n; i++) { const a = h0 + (h1 - h0) * i / n; ff.girder('girder', dir(x, a, -t(a)), dir(x, a, t(a)), .18); if (i < n) { const c = h0 + (h1 - h0) * (i + 1) / n; ff.rod('blue', dir(x, a, -t(a)), dir(x, c, t(c)), .025, 4); } } }
    for (const h of [9.5, 12.5, 15.5, 18.5, tip - .4]) { let pa = null; for (const x of [16, 20, 25, 29, 33.5, 38, 43, 47.5]) { const h0 = R(x) * .97; if (h < h0) { pa = null; continue; } const v = (h - h0) / (tip - h0); if (lead(v) < x) break; const t = th(x, v) * .86; if (pa) for (const s of [-1, 1]) ff.girder('girder', dir(pa[0], h, s * pa[1]), dir(x, h, s * t), .22); pa = [x, t]; } }
  };
  const ff = new Batch('finframe');
  M.finskin = M.skin.clone(); wearOn(M.finskin, .22, .25, 1); M.finskin.side = THREE.DoubleSide; M.finskin.name = 'finskin';
  wing((x, h, t) => V(x, h, t), TIP.up); wing((x, h, t) => V(x, -h, t), TIP.down); wing((x, h, t) => V(x, t, h), TIP.side); wing((x, h, t) => V(x, t, -h), TIP.side);
  const finframe = ff.build(ship); 
  // tail wheel and the bumper round it, windows of the emergency steering station in the lower fin
  const b = new Batch('tail'); b.rod('steel', [38.5, -20.2, 0], [38.5, -22.0, 0], .16, 10); b.torus('rubber', 38.5, -22.32, 0, .4, .18, 'z', 24); b.rod('steel', [38.5, -22.32, -.22], [38.5, -22.32, .22], .2, 12); b.sph('podskin', 38.4, -20.6, 0, 1.9, .3, 14, .45);
  for (const s of [-1, 1]) for (let i = 0; i < 5; i++) { const y = -17.6; b.box('glassO', 34.6 + i * .95, y, s * 1.18, .75, .75, .5); b.box('alu', 34.6 + i * .95, y - .42, s * 1.24, .85, .06, .44); }
  b.build(ship); return { G, hinges, finframe };
}

/* ---------- engine cars: DB 602 V-16, 6.2 m long, four-bladed propeller behind ---------- */
// a doorway in the skin for each: facet k, from yd up; the gangway runs straight across to the car's own door
export const PODS = [[140, 62, 1], [140, 62, -1], [92, 42, 1], [92, 42, -1]].map(([x, a, s]) => { const r = R(x) + 2.75; const k = a > 50 ? 5 : 3, gx = x + 1.52, c = corner(gx, k), d = corner(gx, k + 1), yd = c.y + .1, t = (yd - c.y) / (d.y - c.y), t1 = Math.min(.97, t + 2.05 / (d.y - c.y)); return { x, a, s, k, gx, yd, t0: t, t1, dz: (c.z + (d.z - c.z) * t) * s, y: -Math.cos(a * D2R) * r, z: Math.sin(a * D2R) * r * s }; });
function podR(u) { return Math.pow(Math.max(0, 1 - Math.pow(Math.abs(u - .52) / .52, 2.5)), .62); } // u: 0 tail .. 1 front
import { dials, gauge, luiks } from './car.js';
// a roller door of slats: closed it fills its opening, open it is wound up on a drum over the head, so it never swings into anything.
// at(e, v): the point on the inside of the opening, e = -1 / 1 for its two sides, v = height from 0 to 1 (a little over 1 for the drum)
function shutter(ship, at, H, near) { const g = new THREE.Group(), n = Math.round(H / .085), im = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), M.shut ||= Object.assign(M.podskin.clone(), { name: 'shut' }), n + 1), q = new Batch('luik'), X = V(), Y = V(), Z = V(), m = new THREE.Matrix4(), sc = V(), c = V(); g.name = 'slide'; im.castShadow = im.receiveShadow = true; im.frustumCulled = false; g.add(im); ship.add(g);
  const D = at(-1, 1.045), E = at(1, 1.045), up = V(), ends = [D.clone().lerp(E, -.02), D.clone().lerp(E, 1.02)]; q.rod('gm', D, E, .062, 20); for (const e of ends) q.rod('cast', e, e.clone().lerp(D.clone().lerp(E, .5), .03), .075, 20); for (const e of [-1, 1]) q.path('gmd', Array.from({ length: 9 }, (_, i) => at(e * 1.015, i / 8 * 1.02)), .014, 6); q.build(g);
  const set = t => { t = t * t * (3 - 2 * t); for (let i = 0; i <= n; i++) { const v = i / n + t, a = at(-1, v), b = at(1, v), low = i == 0; if (v > 1.03 && !low) { im.setMatrixAt(i, m.makeScale(0, 0, 0)); continue; } const w = Math.min(v, .985), p = low ? at(-1, w) : a, o = low ? at(1, w) : b; X.copy(o).sub(p); const L = X.length(); X.normalize(); up.copy(at(0, Math.min(w + .02, 1.03))).sub(at(0, w)).normalize(); Z.crossVectors(X, up).normalize(); Y.crossVectors(Z, X); c.copy(p).add(o).multiplyScalar(.5); m.makeBasis(X, Y, Z).scale(sc.set(L, H / n * (low ? .7 : .9), low ? .034 : .016)).setPosition(c); im.setMatrixAt(i, m); } im.instanceMatrix.needsUpdate = true; };
  const o = { t: 0, near, set, id: 'roll' }; set(0); luiks.push(o); }
const ENG = ['eng1', 'eng2', 'eng3', 'eng4', 'eng5', 'eng6'];
PODS.r = podR; const podA = x => podR((x + 3.1) / 6.2); // the car's section is a squarish oval: half height 1.42 r, half width 1.02 r
const podW = (x, y, q = 0) => { const r = podA(x) - q, v = Math.abs((y + .05) / (r * 1.42)); return v >= 1 ? 0 : r * 1.02 * Math.pow(1 - Math.pow(v, 2.6), 1 / 2.6); }; // half width at height y
const podAt = (x, t, q = 0) => { const c = -Math.cos(t), s = Math.sin(t), k = 1 / Math.pow(Math.pow(Math.abs(c), 2.6) + Math.pow(Math.abs(s), 2.6), 1 / 2.6), r = podA(x) - q; return [x, c * k * r * 1.42 - .05, s * k * r * 1.02]; };
// openings: [x, y, half width, half height, side]; side 1 = away from the ship, -1 = the ship's side
export const PDOOR = [1.52, -.1, .36, .92, -1]; const PWIN = [[1.52, .5, .25, .19, 1], [-.12, .56, .27, .17, 1], [-.12, .56, .27, .17, -1]], COWL = 2.7;
export function buildPods(ship) {
  const G = new THREE.Group(); G.name = 'pods'; ship.add(G); const props = [], pods = [];
  // the shell (separate, so it can be cut open)
  const P = [], U = [], I = [], nx = 26, na = 32; for (let i = 0; i <= nx; i++) { const u = i / nx, x = -3.1 + 6.2 * u, r = Math.max(u < .5 ? .26 : 0, podR(u)); for (let j = 0; j <= na; j++) { const t = j / na * Math.PI * 2, c = -Math.cos(t), s = Math.sin(t), sq = 1 / Math.pow(Math.pow(Math.abs(c), 2.6) + Math.pow(Math.abs(s), 2.6), 1 / 2.6); P.push(x, c * sq * r * 1.42 - .05, s * sq * r * 1.02); U.push(j / na * 4, x / 1.6); } } for (let i = 0; i < nx; i++) for (let j = 0; j < na; j++) { const p = i * (na + 1) + j, q = p + na + 1; I.push(p, p + 1, q, p + 1, q + 1, q); }
  const shell = new THREE.BufferGeometry(); shell.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); shell.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); shell.setIndex(I); shell.computeVertexNormals();
  // door, windows and the radiator mouth are cut out of the sheet exactly, in the shader
  const cutOut = (m, side) => { const base = m.onBeforeCompile, key = m.customProgramCacheKey(), holes = [PDOOR, ...PWIN].map(h => `vec2 h=abs(vLp.xy-vec2(${h[0].toFixed(3)},${h[1].toFixed(3)}))-vec2(${(h[2] - .1).toFixed(3)},${(h[3] - .1).toFixed(3)});if(vLp.z*${(h[4] * side).toFixed(1)}>.2&&length(max(h,0.))<.1)discard;`); m.onBeforeCompile = (sh, r) => { base(sh, r); sh.vertexShader = sh.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vLp;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvLp=position;'); sh.fragmentShader = sh.fragmentShader.replace('#include <common>', '#include <common>\nvarying vec3 vLp;').replace('#include <map_fragment>', `if(vLp.x>${COWL})discard;${holes.map(h => '{' + h + '}').join('')}\n#include <map_fragment>`); }; m.customProgramCacheKey = () => key + 'pod' + side; };
  const blade = (() => { // twisted, about 6 m across
    const P = [], I = [], n = 14, m = 8; for (let i = 0; i <= n; i++) { const r = .22 + 2.78 * i / n, c = (.2 + .2 * Math.sin(Math.min(1, i / n * 1.25) * Math.PI * .8)) * (i == n ? .35 : 1), tw = Math.atan2(3.6, 6.28 * Math.max(r, .5)) , t = .075 * (1 - i / n) + .012; for (let j = 0; j <= m; j++) { const a = j / m * Math.PI * 2, u = Math.cos(a) * c, v = Math.sin(a) * t; P.push(u * Math.sin(tw) + v * Math.cos(tw), r, u * Math.cos(tw) - v * Math.sin(tw)); } } for (let i = 0; i < n; i++) for (let j = 0; j < m; j++) { const p = i * (m + 1) + j, q = p + m + 1; I.push(p, q, p + 1, p + 1, q, q + 1); } const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setIndex(I); g.computeVertexNormals(); return g; })();
  PODS.forEach((q, n) => {
    const g = new THREE.Group(); g.position.set(q.x, q.y, q.z); g.rotation.y = q.s * 1.6 * D2R; G.add(g); q.group = g;
    const mat = M.podskin.clone(); wearOn(mat, .3, .7, 1); mat.side = THREE.DoubleSide; cutOut(mat, q.s); const sh = new THREE.Mesh(shell, mat); sh.castShadow = sh.receiveShadow = true; g.add(sh); q.shell = mat; q.shellMesh = sh;
    const e = new Batch('podout'); // front shutters, windows, exhausts
    { const N = 40, ring = (x, k) => Array.from({ length: N + 1 }, (_, i) => podAt(x, i / N * Math.PI * 2, k)); const L = ring(COWL, 0); for (let i = 0; i < N; i++) { e.rod('podskin', L[i], L[i + 1], .045, 10); const a = ring(COWL - .09, .0)[i], c = ring(COWL - .09, 0)[i + 1]; e.quad('dark', [a[0], -.05, 0], a, c, [a[0], -.05, 0]); e.quad('dark', [a[0], -.05, 0], c, a, [a[0], -.05, 0]); }
      for (let y = -.78; y < .7; y += .098) { const w = podW(COWL, y) - .03; if (w > .12) e.box('gm', COWL - .02, y, 0, .085, .012, w * 2, 0, 0, .62); } for (const z of [-.3, 0, .3]) { let h = .1; while (podW(COWL, h) > Math.abs(z) + .03 && h < .8) h += .02; e.rod('cast', [COWL + .035, -h - .08, z], [COWL + .035, h - .02, z], .012, 8); } }
    // round-cornered frames laid on the skin
    const frame = ([x, y, w, h, sd], m, r, o = .1, d = 0) => { const pts = []; for (const [cx, cy, a0] of [[1, 1, 0], [-1, 1, 1], [-1, -1, 2], [1, -1, 3]]) for (let k = 0; k <= 5; k++) { const a = (a0 + k / 5) * Math.PI / 2, X = x + cx * (w - o) + Math.cos(a) * o, Y = y + cy * (h - o) + Math.sin(a) * o; pts.push([X, Y, sd * q.s * (podW(X, Y) + d)]); } pts.push(pts[0]); e.path(m, pts, r, 8); return pts; };
    for (const h of PWIN) { const p = frame(h, 'cast', .02); frame([h[0], h[1], h[2] - .018, h[3] - .018, h[4]], 'rubber', .009, .09); const c = [h[0], h[1], h[4] * q.s * podW(h[0], h[1])]; for (let i = 0; i < p.length - 1; i++) e.quad('glass', c, p[i], p[i + 1], c); } frame(PDOOR, 'cast', .026); 
    // exhausts leave through the shoulders and lead aft
    for (const s of [-1, 1]) { e.tube('exh', [[-1.2, .12, s * .66], [-1.2, .4, s * .72], [-1.22, .66, s * .84], [-1.45, .8, s * 1.02], [-1.85, .8, s * 1.06], [-2.35, .74, s * 1.02]], .07, 14); const z = podW(-1.24, .7); e.torus('cast', -1.27, .7, s * (z + .01), .1, .018, 'z', 20); }
    e.rod('podskin', [-3.0, 0, 0], [-3.62, 0, 0], .3, 16, .2); e.build(g);
    const pr = new THREE.Group(); pr.position.set(-3.55, 0, 0); for (let i = 0; i < 4; i++) { const m = new THREE.Mesh(blade, M.propwood); m.rotation.x = i * Math.PI / 2 + .3; m.castShadow = true; pr.add(m); } const hb = new Batch('hub'); hb.rod('steel', [.14, 0, 0], [-.18, 0, 0], .27, 16); hb.rod('chrome', [-.18, 0, 0], [-.45, 0, 0], .2, 14, .05); hb.build(pr); g.add(pr); props.push(pr);
    const en = new Batch('engine'); engine(en, q.s, n); q.engine = en.build(g, { cast: false });
    // struts and the gangway from the hull
    const s = new Batch('struts'), loc = p => p.clone(), top = V(q.x, q.y, q.z), hullP = (dx, a) => onHull(q.x + dx, q.s * a, -.1);
    for (const [x, y, z, dx, da] of [[-1.37, 1.0, .3, -2.2, 7.5], [1.2, 1.13, .3, 2.2, 7.5], [-1.37, 0, 0, -2.2, -7.5], [2.2, .1, 0, 2.7, -7.5]]) { const g2 = p => new THREE.Vector3(...p).applyAxisAngle(V(0, 1, 0), q.s * 1.6 * D2R).add(top), w = -q.s * podW(x, y), a = hullP(dx, q.a + da), c = g2([x, y, w]), d = a.clone().sub(c).normalize(); s.rod('podskin', a, c, .07, 12); s.rod('cast', c.clone().addScaledVector(d, -.02), c.clone().addScaledVector(d, .09), .12, 16, .08); s.rod('cast', a.clone().addScaledVector(d, -.12), a.clone().addScaledVector(d, .02), .08, 16, .13); }
    { const [dx, dy, w, h] = PDOOR, ax = V(0, 1, 0), an = q.s * 1.6 * D2R, top2 = V(q.x, q.y, q.z), wz = q.z - q.s * .95;
      shutter(ship, (e, v) => { const y = dy - h + .01 + v * (h * 2 - .02), x = dx + e * (w + .03); return V(x, y, -q.s * (podW(x, y) - (v > 1.03 ? .12 : .035))).applyAxisAngle(ax, an).add(top2); }, h * 2, p => Math.abs(p.x - q.x - dx) < 1.1 && Math.abs(p.z - wz) < 1.15 && Math.abs(p.y - Y0 - q.y + 1) < 1);
      const lo = q.s > 0 ? q.k : 35 - q.k, hi = q.s > 0 ? q.k + 1 : 34 - q.k, C = (x, t) => corner(x, lo).lerp(corner(x, hi), t), nn = V(0, C(q.gx, .5).y, C(q.gx, .5).z).normalize(), T = v => q.t0 + (q.t1 - q.t0) * (.015 + v * .97);
      shutter(ship, (e, v) => C(q.gx + e * .425, T(v)).addScaledVector(nn, v > 1.03 ? -.13 : -.02), C(q.gx, q.t0).distanceTo(C(q.gx, q.t1)), p => Math.abs(p.x - q.gx) < 1 && Math.abs(p.y - Y0 - q.yd) < 1.3 && p.z * q.s > q.dz - 1.5 && p.z * q.s < q.dz + 1.75); }
    { const cc = corner(q.gx, q.k), dd = corner(q.gx, q.k + 1), sl = (dd.z - cc.z) / (dd.y - cc.y) * .95, px = q.x + 1.52, pz = q.z - q.s * .92, py = q.y - 1.0, A = V(q.gx, q.yd, q.dz - q.s * .1), B = V(px, py, pz), d = B.clone().sub(A), L = d.length(), n = V(-d.z, 0, d.x).normalize(), m = A.clone().add(B).multiplyScalar(.5); // outside gangway to the car's door
      s.atM(new THREE.Matrix4().lookAt(B, A, V(0, 1, 0)).setPosition(m), () => { s.box('plank', 0, -.03, 0, .84, .04, L + .1); for (const k of [-.4, .4]) s.box('blue', k, -.1, 0, .05, .14, L + .1); }); for (const k of [-.43, .43]) { const f0 = (sl + .22) / Math.abs(pz - A.z), a0 = A.clone().addScaledVector(n, k), b = B.clone().addScaledVector(n, k), a = a0.clone().lerp(b, f0), u = V(0, .95, 0); { const i0 = V(q.gx + Math.sign(k) * .41, q.yd + .96, q.dz), i1 = i0.clone().setZ(i0.z + q.s * (sl - .16)); if (sl > .3) { s.rod('alu', i0, i1, .019, 10); s.rod('alu', i1, i1.clone().setY(q.yd), .013, 8); s.sph('alu', i1.x, i1.y, i1.z, .019, 1, 10); s.sph('alu', i0.x, i0.y, i0.z, .019, 1, 10); } } s.rod('alu', a.clone().add(u), b.clone().add(u), .018, 10); for (const e of [a, b]) s.sph('alu', e.x, e.y + .95, e.z, .018, 1, 10); for (const t of [.01, .5, .98]) { const p = a.clone().lerp(b, t); s.rod('alu', p, p.clone().add(u), .014, 5); } }
      const c = (x, t) => corner(x, q.s > 0 ? q.k : 35 - q.k).lerp(corner(x, q.s > 0 ? q.k + 1 : 34 - q.k), t); for (const x of [q.gx - .46, q.gx + .46]) s.rod('alu', c(x, q.t0), c(x, q.t1), .035, 6); for (const t of [q.t0, q.t1]) s.rod('alu', c(q.gx - .46, t), c(q.gx + .46, t), .035, 6); }
    s.build(G);
  });
  return { G, props };
}
function engine(b, S, S0) { // S: the side away from the ship; the door is on the other
  const T = Math.PI * 2, out = S, inn = -S, X0 = -1.65, FY = -1.02;
  // floor plates that end at the skin, on two bearers
  for (let i = 0; i < 14; i++) { const a = X0 + (2.16 - X0) * i / 14, c = X0 + (2.16 - X0) * (i + 1) / 14, wa = podW(a, FY) - .015, wc = podW(c, FY) - .015; b.quad('tread', [a, FY, -wa], [a, FY, wa], [c, FY, wc], [c, FY, -wc]); b.quad('gmd', [a, FY - .02, -wa], [c, FY - .02, -wc], [c, FY - .02, wc], [a, FY - .02, wa]); }
  for (const s of [-1, 1]) { b.box('gmd', -.45, -.955, s * .42, 2.5, .13, .07); b.box('gm', -.45, -.89, s * .42, 2.5, .012, .11); for (const x of [-1.45, -.35, .7]) { b.rbox('cast', x, -.8, s * .385, .16, .18, .12, .02); for (const d of [-.05, .05]) b.cyl('chrome', x + d, -.878, s * .455, .012, .02, 6); } }
  // crankcase
  b.rbox('cast', -.35, -.42, 0, 2.5, .52, .7, .07); b.rbox('gmd', -.35, -.76, 0, 2.25, .22, .5, .08);
  for (let i = 0; i < 9; i++) for (const s of [-1, 1]) { b.box('gmd', -1.5 + i * .29, -.42, s * .355, .035, .46, .03); if (i < 8) { b.rbox('gm', -1.355 + i * .29, -.46, s * .355, .2, .26, .03, .012); for (const [u, v] of [[-.08, -.1], [.08, -.1], [-.08, .1], [.08, .1]]) b.sph('chrome', -1.355 + i * .29 + u, -.46 + v, s * .373, .011, 1, 6); } }
  // two banks of eight barrels under rocker covers
  for (const s of [-1, 1]) b.atM(new THREE.Matrix4().makeRotationX(s * 25 * D2R).setPosition(-.35, -.3, 0), () => {
    b.box('gmd', 0, .2, 0, 2.4, .1, .38); b.box('cast', 0, .6, 0, 2.4, .06, .36);
    for (let i = 0; i < 8; i++) { const x = -1.05 + i * .3; b.cyl('dark', x, .41, 0, .128, .36, 20); for (let k = 0; k < 7; k++) b.cyl('steel', x, .27 + k * .048, 0, .145, .012, 20); b.rbox('gm', x, .73, 0, .275, .2, .34, .045); b.cyl('cast', x, .84, 0, .06, .03, 16); b.cyl('chrome', x, .865, 0, .025, .04, 6); for (const [u, v] of [[-.1, -.13], [.1, -.13], [-.1, .13], [.1, .13]]) b.cyl('chrome', x + u, .834, v, .013, .02, 6); for (const u of [-.07, .07]) b.rod('chrome', [x + u, .22, -s * .165], [x + u, .6, -s * .165], .011, 8); } });
  // fuel pump in the vee, one line to each cylinder head
  const L = (x, y, z, s) => { const a = s * 25 * D2R; return [x - .35, -.3 + y * Math.cos(a) - z * Math.sin(a), y * Math.sin(a) + z * Math.cos(a)]; };
  b.rbox('cast', -.35, .06, 0, 1.9, .16, .17, .04); b.rod('gmd', [-1.2, .24, 0], [.58, .24, 0], .03, 12);
  for (let i = 0; i < 8; i++) { const x = -1.05 + i * .3; b.cyl('gmd', x - .35, .16, 0, .03, .08, 12); for (const s of [-1, 1]) { const p = [x - .35, .2, s * .02], q = L(x, .885, 0, s); b.tube('brass', [p, [p[0] + .03, .42, s * .05], [q[0], q[1] + .06, q[2] - s * .07], q], .008, 6, 14); } }
  // near end: timing case with hub and bolts, two magnetos, oil filters, coolant pipes to the radiator
  b.rod('cast', [.86, -.24, 0], [.99, -.24, 0], .45, 36); b.rod('gm', [.99, -.24, 0], [1.04, -.24, 0], .38, 36, .33); b.rod('gmd', [1.04, -.24, 0], [1.085, -.24, 0], .18, 28, .14); b.rod('chrome', [1.085, -.24, 0], [1.11, -.24, 0], .045, 6);
  for (let i = 0; i < 18; i++) { const a = i / 18 * T; b.rod('chrome', [.985, -.24 + Math.cos(a) * .415, Math.sin(a) * .415], [1.005, -.24 + Math.cos(a) * .415, Math.sin(a) * .415], .014, 6); }
  for (const s of [-1, 1]) { b.rbox('black', .95, .24, s * .13, .2, .15, .13, .03); b.rod('gmd', [.82, .22, s * .13], [.86, .22, s * .13], .05, 16); for (let k = 0; k < 4; k++) { const q = L(1.05 - k * .3, .8, -s * .17, s); b.tube('rubber', [[1.05, .24 + (k % 2) * .05, s * (.1 + (k >> 1) * .05)], [1.08, .4, s * .12], [.92 - k * .02, .44 + k * .012, s * .13], [q[0] + .04, q[1] + .05, q[2]], q], .007, 5, 20); }
    b.cyl('obrass', .96, -.52, s * .58, .07, .24, 18); b.cyl('cast', .96, -.385, s * .58, .078, .035, 18); b.sph('obrass', .96, -.64, s * .58, .07, .6, 14); b.tube('obrass', [[.96, -.37, s * .58], [.96, -.31, s * .57], [.93, -.29, s * .5], [.93, -.29, s * .42]], .014, 8); b.tube('obrass', [[.89, -.55, s * .58], [.8, -.62, s * .52], [.6, -.64, s * .47], [-1.3, -.64, s * .47]], .014, 8); b.box('gmd', .96, -.86, s * .58, .1, .3, .06);
    const p = L(1.185, .72, 0, s), x1 = 1.98; b.rod('cast', [p[0] - .01, p[1], p[2]], [p[0] + .03, p[1], p[2]], .062, 16); b.tube('gm', [p, [p[0] + .09, p[1] + .02, p[2]], [p[0] + .13, p[1] + .16, p[2]], [p[0] + .14, .84, s * .34], [p[0] + .24, 1.02, s * .34], [1.3, 1.07, s * .34], [1.75, 1.03, s * .34], [2.02, .9, s * .33], [2.1, .7, s * .33], [2.12, .42, s * .33], [2.16, .37, s * .33]], .034, 14, 80); }
  // exhaust: a branch from every barrel into a lagged collector
  for (const s of [-1, 1]) { for (let i = 0; i < 8; i++) { const x = -1.05 + i * .3, p = L(x, .52, s * .13, s); b.tube('exh', [p, [p[0], p[1] - .0, p[2] + s * .07], [p[0] - .02, .13, s * .6], [p[0] - .05, .12, s * .66]], .04, 10, 12); } b.rod('exh', [-1.5, .12, s * .66], [.78, .12, s * .66], .065, 16); for (const x of [-1.5, .78]) b.rod('cast', [x - .012, .12, s * .66], [x + .012, .12, s * .66], .085, 16); }
  // reduction gear and shaft to the propeller
  b.rod('steel', [-1.72, -.2, 0], [-1.58, -.2, 0], .5, 32); for (let i = 0; i < 16; i++) b.sph('chrome', -1.725, -.2 + Math.cos(i / 16 * T) * .46, Math.sin(i / 16 * T) * .46, .016, 1, 6); b.rod('cast', [-1.72, -.2, 0], [-2.2, -.03, 0], .4, 28, .26); b.rod('chrome', [-2.2, -.01, 0], [-3.2, 0, 0], .08, 16);
  // drilled ribs, flanged, clear of door and windows
  for (const x of [-1.7, -.66, .42, 1.04, 2.0]) { const n = 40; for (let k = 0; k < n; k++) { const a = k / n * T, c = (k + 1) / n * T, A = podAt(x, a, .012), C = podAt(x, c, .012), D = podAt(x, c, .095), E = podAt(x, a, .095); if (Math.max(A[1], C[1]) < FY) continue; b.quad('drill', E, A, C, D, [0, k * 1.25, 1, k * 1.25 + 1.25]); b.rod('alu', E, D, .009, 6); const w = .022, f = p => [[p[0] - w, p[1], p[2]], [p[0] + w, p[1], p[2]]], [a1, a2] = f(A), [c1, c2] = f(C); b.quad('gmd', a1, a2, c2, c1); b.quad('gmd', c1, c2, a2, a1); } }
  // three service pipes a side run inside the ribs, clipped to each one
  for (const s of [-1, 1]) [[2.5, 'gm', .014], [2.62, 'obrass', .01], [2.74, 'gm', .014]].forEach(([t, m, r]) => { const xs = [-1.7, -1.2, -.66, -.1, .42, 1.04, 1.5, 2.0], P = xs.map(x => podAt(x, s * t, .118)); b.tube(m, P, r, 8, 40); for (const x of [-1.7, -.66, .42, 1.04, 2.0]) { const p = podAt(x, s * t, .118), q = podAt(x, s * t, .09); b.rod('cast', [x - .015, p[1], p[2]], [x + .015, p[1], p[2]], r + .008, 10); b.rod('cast', p, q, .007, 6); } });
  // bulkhead with the radiator, and the car's own instruments facing the mechanic
  { const x = 2.2, n = 40; for (let k = 0; k < n; k++) { const a = podAt(x, k / n * T, .01), c = podAt(x, (k + 1) / n * T, .01); b.quad('gmd', [x, -.05, 0], c, a, [x, -.05, 0]); b.quad('gmd', [x, -.05, 0], a, c, [x, -.05, 0]); } b.rbox('cast', 2.17, -.2, 0, .06, 1.16, .96, .02); b.box('dark', 2.137, -.2, 0, .01, 1.06, .86); for (let i = 0; i < 26; i++) b.box('gm', 2.128, -.7 + i * .04, 0, .014, .006, .86); for (const z of [-.29, 0, .29]) b.box('cast', 2.122, -.2, z, .012, 1.06, .022);
    b.at(2.1, .52, 0, -Math.PI / 2, () => { b.rbox('bake', 0, 0, .0, .52, .34, .03, .02); for (const [u, v] of [[-.22, -.14], [.22, -.14], [-.22, .14], [.22, .14]]) { b.rod('cast', [u, v, -.1], [u, v, .02], .012, 8); } ENG.forEach((d, i) => gauge(b, d, -.165 + (i % 3) * .165, i < 3 ? .078 : -.078, .015, .062, .02)); }); }
  // away from the ship: gauge board, fuel cock with its wheel on a bracket, engine telegraph, tools under the window
  const face = (x, y, d, f) => b.at(x, y, S * (podW(x, y) - d), S > 0 ? Math.PI : 0, f);
  face(.73, .5, .15, () => { b.box('wood', 0, 0, 0, .5, .3, .024); for (const u of [-.21, .21]) for (const v of [-.11, .11]) b.rod('cast', [u, v, -.075], [u, v, .018], .01, 8); gauge(b, ENG[0], -.15, .03, .012, .07, .025); gauge(b, ENG[1], .02, .03, .012, .07, .025); gauge(b, ENG[2], .17, .03, .012, .055, .025); for (let i = 0; i < 4; i++) { b.cyl('obrass', -.17 + i * .11, -.1, .03, .012, .04, 8); b.part('ck' + S0 + i, -.17 + i * .11, -.075, .05, b => { b.rod('bake', [0, 0, -.02], [0, 0, .018], .009, 8); b.rod('redP', [0, 0, .016], [0, .04, .016], .006, 8); }); } });
  face(1.52, .03, .2, () => { b.box('cast', 0, 0, -.17, .1, .26, .014); b.rod('cast', [0, 0, -.17], [0, 0, -.06], .035, 16, .026); b.rod('chrome', [0, 0, -.06], [0, 0, .015], .012, 10); b.part('fw' + S0, 0, 0, 0, b => { b.torus('alu', 0, 0, 0, .125, .013, 'z', 36); b.rod('cast', [0, 0, -.018], [0, 0, .018], .028, 16); for (let i = 0; i < 5; i++) { const a = i / 5 * T; b.rod('alu', [0, 0, 0], [Math.cos(a) * .122, Math.sin(a) * .122, 0], .008, 8); } b.sph('redP', 0, .125, .012, .014, 1, 8); }); b.tube('obrass', [[0, -.03, -.12], [0, -.16, -.12], [-.02, -.3, -.1], [-.02, -.66, -.02]], .014, 8); });
  b.at(1.86, .2, S * .5, -Math.PI / 2, () => { b.rbox('cast', 0, 0, 0, .2, .26, .09, .03); b.disc(dials.tele, 0, .03, .047, .088); b.part('ta' + S0, 0, .03, .054, b => { b.rod('obrass', [0, 0, 0], [0, .078, 0], .006, 8); b.sph('redP', 0, .088, .002, .013, 1, 10); }); b.rod('cast', [0, -.13, 0], [0, -1.21, 0], .02, 12); b.rod('cast', [0, -1.22, 0], [0, -1.2, 0], .08, 18); });
  for (const s of [out, inn]) { const x = -.12, z = s * (podW(x, .24) - .05); b.box('wood', x, .24, z, .84, .05, .05); for (let i = 0; i < 9; i++) { const u = x - .36 + i * .09, l = .1 + (i * 7 % 5) * .02, w = z - s * .034; b.rod('chrome', [u, .25, w], [u, .25 - l, w], .008, 8); b.rod('steel', [u, .25 - l, w - s * .002], [u, .25 - l, w + s * .002], .018, 6); b.torus('chrome', u, .268, w, .016, .005, 'z', 12); } }
  // fire extinguisher, inspection lamp, oil can and rag on the ship's side; folding seat
  { const z = inn * (podW(.72, -.3) - .1); b.cyl('redP', .72, -.3, z, .062, .34, 20); b.sph('redP', .72, -.13, z, .062, .7, 14); b.cyl('obrass', .72, -.07, z, .018, .06, 10); b.tube('rubber', [[.72, -.06, z], [.78, -.05, z], [.8, -.14, z], [.79, -.34, z]], .009, 6); for (const y of [-.4, -.22]) b.torus('cast', .72, y, z, .066, .006, 'y', 22); b.box('cast', .72, -.31, z - inn * -.075, .05, .26, .02); }
  b.rbox('leather', 1.3, -.56, out * .6, .3, .05, .28, .02); b.box('gm', 1.3, -.595, out * .6, .28, .015, .26); b.rod('gm', [1.3, -.6, out * .56], [1.3, -1.0, out * .7], .016, 8); b.rod('gm', [1.3, -.6, out * .72], [1.3, -.62, out * (podW(1.3, -.62) - .04)], .016, 8);
  for (const x of [-1.15, .72, 1.52]) { b.cyl('cast', x, podAt(x, Math.PI, .02)[1] - .02, 0, .06, .05, 16); b.sph('lamp', x, podAt(x, Math.PI, .02)[1] - .07, 0, .042, 1.2, 12); }
  b.tube('rubber', [[-1.15, 1.2, 0], [-.6, podAt(-.6, Math.PI, .1)[1] - .01, 0], [.42, podAt(.42, Math.PI, .1)[1] - .012, 0], [1.04, podAt(1.04, Math.PI, .1)[1] - .012, 0], [1.52, podAt(1.52, Math.PI, .04)[1], 0]], .008, 6, 40);
}
