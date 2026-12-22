// Skin, lattice frame, gas cells, axial walkway, fins and engine cars.
import { THREE, wearOn, TAIL, NOSE, RINGS, DECK, R, corner, onHull, hw, keelY, Batch, M, T, tex, canvas, floor, lamp, D2R, Y0, rnd, cell, solid } from './core.js';
const V = (x, y, z) => new THREE.Vector3(x, y, z);

// every ring: 15 main ones and two lighter ones between each pair
export const FRAMES = (() => { const all = [TAIL + 1.2, 8, 14], b = [...RINGS, 244.5]; for (let i = 0; i < b.length - 1; i++) { const n = i == b.length - 2 ? 3 : 3; for (let k = 0; k < n; k++) all.push(b[i] + (b[i + 1] - b[i]) * k / n); } all.push(244.5); return all; })();
const winFacet = k => k == 3 || k == 31 || k == 1 || k == 33; // facets 35-45 deg (A deck) and 15-25 deg (B deck), both sides

const hwA = x => hw(x, DECK.A);
export function buildSkin(ship) {
  const X = [TAIL, ...FRAMES, 245.9, 246.6, NOSE], P = [], N = [], U = [], C = [], I = [];
  // finer steps in the ends, so the curve of the nose is smooth
  const xs = []; for (let i = 0; i < X.length - 1; i++) { const n = X[i] > 218 || X[i] < 33 ? 3 : 1; for (let k = 0; k < n; k++) xs.push(X[i] + (X[i + 1] - X[i]) * k / n); } xs.push(NOSE);
  for (let k = 0; k < 36; k++) for (let i = 0; i < xs.length - 1; i++) {
    const a = xs[i], b = xs[i + 1]; if (winFacet(k) && a > 172.9 && b < 188.1) continue;
    const q = [corner(a, k), corner(b, k), corner(b, k + 1), corner(a, k + 1)], o = P.length / 3;
    const n = q[1].clone().sub(q[0]).add(q[2].clone().sub(q[3])).cross(q[3].clone().sub(q[0]).add(q[2].clone().sub(q[1]))).normalize().negate();
    const mid = V(0, q[0].y + q[2].y, q[0].z + q[2].z); if (n.dot(mid) < 0) n.negate();
    q.forEach((p, j) => { const xx = j == 0 || j == 3 ? a : b, r = V(0, p.y, p.z).normalize(), sl = (R(xx - .4) - R(xx + .4)) / .8, s = r.clone().setX(Math.max(-4, Math.min(4, sl))).normalize().lerp(n, .55).normalize(); P.push(p.x, p.y, p.z); N.push(s.x, s.y, s.z);
      U.push(j < 2 ? 0 : 1, xx / 5); const up = (p.y / 20 + 1) / 2, d = .82 + .13 * up + .05 * Math.sin(k * 7.3 + Math.floor(a / 15) * 3.1); C.push(d, d, d * 1.005); });
    I.push(o, o + 2, o + 1, o, o + 3, o + 2);
  }
  const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(N, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); g.setAttribute('color', new THREE.Float32BufferAttribute(C, 3)); g.setIndex(I);
  // make sure every triangle faces outwards
  { const p = g.attributes.position, ix = g.index, A = V(), B = V(), D = V(); for (let i = 0; i < ix.count; i += 3) { const a = ix.getX(i), b = ix.getX(i + 1), c = ix.getX(i + 2); A.fromBufferAttribute(p, a); B.fromBufferAttribute(p, b).sub(A); D.fromBufferAttribute(p, c).sub(A); if (B.cross(D).dot(V(0, A.y, A.z)) < 0) { ix.setX(i + 1, c); ix.setX(i + 2, b); } } }
  const G = new THREE.Group(); G.name = 'skin'; ship.add(G);
  const m = new THREE.Mesh(g, M.skin); m.castShadow = m.receiveShadow = true; G.add(m); const mi = new THREE.Mesh(g, M.skinIn); G.add(mi);

  // window bands of the passenger decks: glass, bars and the cloth round them. t runs up the facet.
  const b = new Batch('bands'), bi = new Batch('bandsIn');
  for (const [k, t0, t1, rows, cream] of [[3, .27, .84, 2, 1], [31, .27, .84, 2, 1], [1, .1, .52, 1, 0], [33, .1, .52, 1, 0]]) {
    const right = k < 18, P = (x, t, off = 0) => { const A = corner(x, right ? k : k + 1, off), B = corner(x, right ? k + 1 : k, off); return A.lerp(B, t); };
    const sheet = (xa, xb, a, c) => { const cr = cream ? (c <= t0 ? 'dado' : 'fabric') : 'greyW'; const o = [P(xa, a), P(xb, a), P(xb, c), P(xa, c)], D = cream ? -.5 : -.3, q = [P(xa, a, D), P(xb, a, D), P(xb, c, D), P(xa, c, D)]; right ? (b.quad('podskin', o[1], o[0], o[3], o[2]), bi.quad(cr, q[0], q[1], q[2], q[3])) : (b.quad('podskin', o[0], o[1], o[2], o[3]), bi.quad(cr, q[1], q[0], q[3], q[2])); };
    const F = [173, 178, 183, 188]; // three groups, as in the photograph of passengers at the windows
    for (let i = 0; i < 3; i++) for (const [a, c] of [[0, t0], [t1, 1]]) sheet(F[i], F[i + 1], a, c);
    if (cream) for (let i = 0; i < 3; i++) { const e = x => P(x, .01, -.56), fl = x => [x, DECK.A - .02, (right ? 1 : -1) * Math.min(Math.abs(e(x).z), Math.abs(P(x, 0).z), hwA(x) - .07)]; bi.quad('dado', P(F[i], .06, -.5), P(F[i + 1], .06, -.5), e(F[i + 1]), e(F[i])); bi.quad('dado', e(F[i]), e(F[i + 1]), fl(F[i + 1]), fl(F[i])); }
    else for (let i = 0; i < 3; i++) { const z = (right ? 1 : -1) * DECK.Bz; bi.quad('greyW', [F[i], DECK.B - .03, z], [F[i + 1], DECK.B - .03, z], P(F[i + 1], .03, -.32), P(F[i], .03, -.32)); }
    for (let i = 0; i < 3; i++) { const a = F[i] + .32, e = F[i + 1] - .32, n = 5; sheet(F[i], a, t0, t1); sheet(e, F[i + 1], t0, t1);
      for (const t of [t0, t1]) bi.quad(cream ? 'fabric' : 'greyW', P(a, t), P(e, t), P(e, t, cream ? -.5 : -.3), P(a, t, cream ? -.5 : -.3)); for (const x of [a, e]) bi.quad(cream ? 'fabric' : 'greyW', P(x, t0), P(x, t1), P(x, t1, cream ? -.5 : -.3), P(x, t0, cream ? -.5 : -.3));
      for (let r = 0; r <= rows; r++) { const t = t0 + (t1 - t0) * r / rows; b.rod('alu', P(a, t), P(e, t), .028, 4); }
      for (let c = 0; c <= n; c++) { const x = a + (e - a) * c / n; b.rod('alu', P(x, t0), P(x, t1), .024, 4); }
      b.quad('glass', P(a, t0, -.01), P(e, t0, -.01), P(e, t1, -.01), P(a, t1, -.01)); }
  }
  b.build(G); bi.build(G, { cast: false });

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
  const b = new Batch('frame'), lines = [], L = (a, c) => lines.push(a.x, a.y, a.z, c.x, c.y, c.z), main = new Set(RINGS), OFF = -.3;
  const inDeck = (x, k) => x > 173.2 && x < 187.8 && (k % 36 <= 5 || k % 36 >= 32);
  for (let k = 0; k < 36; k++) for (let i = 0; i < FRAMES.length - 1; i++) { const a = FRAMES[i], c = FRAMES[i + 1]; if (R(a) < 1.6 && k % 3) continue; if (winFacet(k % 36) && a > 172.9 && c < 188.1 && 0) continue; b.girder('girder', corner(a, k, OFF), corner(c, k, OFF), .26, V(0, 1, 0).applyAxisAngle(V(1, 0, 0), 0)); }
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
    for (const s of [-1, 1]) { b.rod('alu', [a, 1.42, s * .95], [c, 1.42, s * .95], .17, 14); for (let x = a; x < c; x += .6) b.torus('steel', x, 1.42, s * .95, .173, .008, 'x', 16); b.rod('alu', [a, -1.45, s * .85], [c, -1.45, s * .85], .12, 12); }
    for (let x = a; x < c - 1; x += 2.5) for (const s of [-1, 1]) { const e = Math.min(c, x + 2.5), q = 1.9; for (const [f, g2] of [[-.62, .62], [.62, -.62]]) b.rod('steel', [x, Math.sin(f) * q, s * Math.cos(f) * q], [e, Math.sin(g2) * q, s * Math.cos(g2) * q], .008, 4); b.sph('lamp', x + 1.25, 1.62, 0, .05, 1.5, 8); b.cyl('steel', x + 1.25, 1.72, 0, .05, .07, 10); } for (let x = a; x < c; x += 2.5) { hoop(x); for (const s of [-1, 1]) { b.rod('alu', [x + .2, -.95, s * .4], [x + .2, .02, s * .4], .021, 8); b.sph('alu', x + .2, .03, s * .4, .025, 1, 6); const e = Math.min(c, x + 2.5) + .2; for (const [y, dp] of [[0, .13], [-.45, .11]]) { let p = null; for (let i = 0; i <= 6; i++) { const t = i / 6, q = [x + .2 + (e - x - .2) * t, y - dp * 4 * t * (1 - t), s * .4]; if (p) chain(p, q); p = q; } } } if (Math.round((x - a) / 2.5) % 2 == 0) for (const s of [-1, 1]) { b.sph('lamp', x, .5, s * 1.6, .045, 1.3, 8); b.cyl('brass', x, .585, s * 1.6, .035, .05, 8); for (let i = 0; i < 6; i++) { const an = i * 1.047; b.path('brass', [[x, .58, s * 1.6], [x + Math.cos(an) * .065, .5, s * 1.6 + Math.sin(an) * .065], [x, .41, s * 1.6]], .004, 3); } } }
    b.box('perf', (a + c) / 2, -.93, 0, c - a, .012, .6); for (const s of [-1, 1]) { b.box('alu', (a + c) / 2, -.9, s * .31, c - a, .09, .015); for (let i = 0; i < 4; i++) b.rod(['alu', 'greyM', 'brass', 'steel'][i], [a, -1.12 - i * .012, s * (.52 + i * .075)], [c, -1.12 - i * .012, s * (.52 + i * .075)], .014 + i * .004, 5); } }
  floor(RINGS[0], RINGS[14], -.3, .3, -.92);
  for (let x = 24; x < 232; x += 9) lamp(x, 1.2, 0, '#ffd092', 3, 10);
  
  // valves: 14 manoeuvring and 14 automatic, just over the walkway
  for (let i = 1; i < 15; i++) { const x = (RINGS[i - 1] + RINGS[i]) / 2; for (const s of [-1, 1]) { b.rod('brass', [x + s * 1.2, 1.12, .3], [x + s * 1.2, 1.24, .3], .17, 18); b.torus('alu', x + s * 1.2, 1.12, .3, .18, .015, 'y', 18); b.rod('alu', [x + s * 1.2, 1.12, .3], [x + s * 1.2, .5, .5], .006, 4); } }
  // ladders at rings 62, 123.5 and 188
  for (const x of [62, 123.5, 188]) { const y0 = keelY(x) - (x == 188 ? .1 : 0); for (const s of [-1, 1]) b.rod('alu', [x + .5, y0, s * .22 + .75], [x + .5, .2, s * .22 + .75], .025, 5); for (let y = y0 + .3; y < .1; y += .3) b.rod('alu', [x + .5, y, .53], [x + .5, y, .97], .014, 4); }
  const G = b.build(ship, { cast: true, chunk: 24 }); G.name = 'frame';
  const lg = new THREE.BufferGeometry(); lg.setAttribute('position', new THREE.Float32BufferAttribute(lines, 3)); const lm = new THREE.LineSegments(lg, M.wire = new THREE.LineBasicMaterial({ color: '#aeb9c2', transparent: true, opacity: .42 })); G.add(lm);
  return G;
}

export function buildCells(ship) {
  const G = new THREE.Group(); G.name = 'cells'; ship.add(G); const ends = [3.5, ...RINGS, 244.6];
  for (let c = 0; c < 16; c++) {
    const sh = c == 0 || c == 15 ? .08 : 2.2, a = ends[c] + .5, e = ends[c + 1] - .5, nx = 14, na = 72, P = [], U = [], I = [];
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
export const PODS = [[140, 62, 1], [140, 62, -1], [92, 42, 1], [92, 42, -1]].map(([x, a, s]) => { const r = R(x) + 2.75; return { x, a, s, y: -Math.cos(a * D2R) * r, z: Math.sin(a * D2R) * r * s }; });
function podR(u) { return Math.pow(Math.max(0, 1 - Math.pow(Math.abs(u - .52) / .52, 2.5)), .62); } // u: 0 tail .. 1 front
export function buildPods(ship) {
  const G = new THREE.Group(); G.name = 'pods'; ship.add(G); const props = [], pods = [];
  // the shell (separate, so it can be cut open)
  const P = [], U = [], I = [], nx = 26, na = 32; for (let i = 0; i <= nx; i++) { const u = i / nx, x = -3.1 + 6.2 * u, r = Math.max(u < .5 ? .26 : 0, podR(u)); for (let j = 0; j <= na; j++) { const t = j / na * Math.PI * 2, c = -Math.cos(t), s = Math.sin(t), sq = 1 / Math.pow(Math.pow(Math.abs(c), 2.6) + Math.pow(Math.abs(s), 2.6), 1 / 2.6); P.push(x, c * sq * r * 1.42 - .05, s * sq * r * 1.02); U.push(j / na * 4, x / 1.6); } } for (let i = 0; i < nx; i++) for (let j = 0; j < na; j++) { const p = i * (na + 1) + j, q = p + na + 1; I.push(p, p + 1, q, p + 1, q + 1, q); }
  const shell = new THREE.BufferGeometry(); shell.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); shell.setAttribute('uv', new THREE.Float32BufferAttribute(U, 2)); shell.setIndex(I); shell.computeVertexNormals();
  const blade = (() => { // twisted, about 6 m across
    const P = [], I = [], n = 14, m = 8; for (let i = 0; i <= n; i++) { const r = .22 + 2.78 * i / n, c = (.2 + .2 * Math.sin(Math.min(1, i / n * 1.25) * Math.PI * .8)) * (i == n ? .35 : 1), tw = Math.atan2(3.6, 6.28 * Math.max(r, .5)) , t = .075 * (1 - i / n) + .012; for (let j = 0; j <= m; j++) { const a = j / m * Math.PI * 2, u = Math.cos(a) * c, v = Math.sin(a) * t; P.push(u * Math.sin(tw) + v * Math.cos(tw), r, u * Math.cos(tw) - v * Math.sin(tw)); } } for (let i = 0; i < n; i++) for (let j = 0; j < m; j++) { const p = i * (m + 1) + j, q = p + m + 1; I.push(p, q, p + 1, p + 1, q, q + 1); } const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setIndex(I); g.computeVertexNormals(); return g; })();
  PODS.forEach((q, n) => {
    const g = new THREE.Group(); g.position.set(q.x, q.y, q.z); g.rotation.y = q.s * 1.6 * D2R; G.add(g); q.group = g;
    const mat = M.podskin.clone(); wearOn(mat, .3, .7, 1); mat.side = THREE.DoubleSide; const sh = new THREE.Mesh(shell, mat); sh.castShadow = sh.receiveShadow = true; g.add(sh); q.shell = mat; q.shellMesh = sh;
    const e = new Batch('podout'); // front shutters, windows, exhausts
    for (let i = 0; i < 8; i++) { const a = i / 8 * Math.PI * 2 + .39, rr = .82; e.box('greyM', 2.86, Math.cos(a) * rr * .9 - .05, Math.sin(a) * rr * .66, .05, .5, .5, 0, 0, 0); } e.rod('dark', [2.86, -.05, 0], [3.0, -.05, 0], .62, 20, .5); for (let i = -4; i <= 4; i++) e.box('alu', 3.02, i * .11 - .05, 0, .02, .02, Math.sqrt(Math.max(0, .27 - i * i * .0121)) * 1.9);
    for (const s of [-1, 1]) { for (const x of [.7, 1.45]) { e.box('glassO', x, .5, s * .985, .5, .42, .05); e.box('alu', x, .27, s * .99, .58, .04, .05); } e.path('steel', [[-.9, .72, s * .88], [-1.1, .8, s * 1.12], [-2.1, .72, s * 1.1]], .09, 8); }
    e.rod('podskin', [-3.0, 0, 0], [-3.62, 0, 0], .3, 16, .2); e.build(g);
    const pr = new THREE.Group(); pr.position.set(-3.55, 0, 0); for (let i = 0; i < 4; i++) { const m = new THREE.Mesh(blade, M.propwood); m.rotation.x = i * Math.PI / 2 + .3; m.castShadow = true; pr.add(m); } const hb = new Batch('hub'); hb.rod('steel', [.14, 0, 0], [-.18, 0, 0], .27, 16); hb.rod('chrome', [-.18, 0, 0], [-.45, 0, 0], .2, 14, .05); hb.build(pr); g.add(pr); props.push(pr);
    const en = new Batch('engine'); engine(en); q.engine = en.build(g, { cast: false });
    // struts and the gangway from the hull
    const s = new Batch('struts'), loc = p => p.clone(), top = V(q.x, q.y, q.z), hullP = (dx, a) => onHull(q.x + dx, q.s * a, -.1);
    for (const dx of [-1.9, 1.9]) { for (const da of [-7.5, 7.5]) s.rod('podskin', hullP(dx * 1.15, q.a + da), V(q.x + dx * .72, q.y + (da > 0 ? 1.0 : .1), q.z - q.s * (da > 0 ? .1 : .72)), .075, 8); }
    s.girder('blue', hullP(0, q.a + 1), V(q.x, q.y + .75, q.z - q.s * .55), .5); for (const d of [-.36, .36]) s.rod('alu', hullP(d, q.a + 4), V(q.x + d, q.y + 1.5, q.z - q.s * .4), .02, 5);
    s.build(G);
  });
  return { G, props };
}
function engine(b) {
  b.box('steel', -.35, -.42, 0, 2.5, .5, .72); for (const s of [-1, 1]) { b.at(-.35, -.02, 0, 0, () => 0); const rx = -s * 25 * D2R; b.atM(new THREE.Matrix4().makeRotationX(s * 25 * D2R).setPosition(-.35, -.3, 0), () => { b.box('steel', 0, .38, 0, 2.4, .55, .34); b.box('alu', 0, .73, 0, 2.5, .18, .36); for (let i = 0; i < 8; i++) { const x = -1.05 + i * .3; b.box('dark', x, .42, s * .185, .19, .3, .04); b.rod('brass', [x, .62, s * .19], [x, .3, s * .24], .012, 5); b.cyl('chrome', x, .84, 0, .03, .05, 6); b.box('chrome', x + .15, .73, 0, .015, .2, .38); } b.rod('steel', [-1.2, .55, -s * .26], [1.25, .55, -s * .26], .075, 10); }); }
  b.rod('chrome', [-1.5, .5, 0], [1.1, .5, 0], .08, 10); b.rod('alu', [-1.6, -.35, 0], [-2.1, -.18, 0], .42, 20, .3); for (let i = 0; i < 12; i++) { const a = i / 12 * 6.283; b.rod('steel', [-1.6, -.35 + Math.cos(a) * .41, Math.sin(a) * .41], [-2.08, -.18 + Math.cos(a) * .3, Math.sin(a) * .3], .018, 4); } b.rod('steel', [-2.1, 0, 0], [-3.3, 0, 0], .09, 10);
  for (const s of [-1, 1]) { b.girder('blue', V(-2.6, -.8, s * .42), V(2.2, -.95, s * .42), .16); for (const x of [-1.4, 0, 1.2]) b.rod('blue', [x, -.9, s * .42], [x, -.4, s * .36], .035, 5); }
  b.box('plank', .4, -1.02, 0, 4.4, .04, 1.3); b.box('dark', 2.35, -.05, 0, .28, 1.5, 1.2); for (let i = 0; i < 12; i++) b.box('greyM', 2.2, -.7 + i * .12, 0, .02, .03, 1.15); // radiator
  b.rod('brass', [1.5, .2, -.55], [1.5, .78, -.55], .13, 12); b.cyl('alu', 1.75, .1, .5, .2, .8, 12); b.box('black', 1.95, .55, 0, .1, .5, .7); for (let i = 0; i < 6; i++) b.rod('enamel', [1.9, .42 + (i % 2) * .22, -.24 + (i >> 1) * .24], [1.88, .42 + (i % 2) * .22, -.24 + (i >> 1) * .24], .08, 14);
  // exhaust branches into a collector, gear case, oil filters, ribs, gauge board, tools
  for (const s of [-1, 1]) { for (let i = 0; i < 8; i++) { const x = -1.4 + i * .3; b.path('exh', [[x, .18, s * .42], [x, .16, s * .58], [x - .06, .1, s * .64]], .045, 8); } b.rod('exh', [-1.5, .1, s * .64], [.85, .1, s * .64], .075, 12); }
  b.rod('steel', [-1.62, -.2, 0], [-1.5, -.2, 0], .52, 26); for (let i = 0; i < 16; i++) b.sph('chrome', -1.63, -.2 + Math.cos(i * .393) * .47, Math.sin(i * .393) * .47, .018, 1, 6); for (const s of [-1, 1]) b.rod('steel', [-1.7, .1, s * .36], [-1.5, .1, s * .36], .16, 16);
  for (const [x, s] of [[.95, 1], [.95, -1]]) { b.cyl('brass', x, -.42, s * .5, .075, .24, 14); b.cyl('alu', x, -.28, s * .5, .08, .04, 14); b.sph('brass', x, -.54, s * .5, .075, .7, 12); }
  for (const x of [-1.7, -.6, .45, 1.4, 2.05]) { const u = (x + 3.1) / 6.2, r = podR(u) - .03, n = 26, P = (k, q) => { const t = k / n * Math.PI * 2, c = -Math.cos(t), s = Math.sin(t), sq = 1 / Math.pow(Math.pow(Math.abs(c), 2.6) + Math.pow(Math.abs(s), 2.6), 1 / 2.6); return [c * sq * (r - q) * 1.42 - .05, s * sq * (r - q) * 1.02]; }; for (let k = 0; k < n; k++) { const a = P(k, 0), c = P(k + 1, 0), d = P(k + 1, .1), e = P(k, .1); b.quad('drill', [x, ...e], [x, ...a], [x, ...c], [x, ...d], [0, k * 1.5, 1, k * 1.5 + 1.5]); b.rod('alu', [x, ...e], [x, ...d], .01, 4); } }
  for (const s of [-1, 1]) for (let i = 0; i < 3; i++) b.rod('alu', [-1.7, 1.02 - i * .0, s * (.2 + i * .2)], [2.05, 1.02, s * (.2 + i * .2)], .012, 4);
  b.box('wood', .9, .55, -.86, .7, .34, .03); for (let i = 0; i < 3; i++) b.rod('enamel', [.68 + i * .22, .6, -.84], [.68 + i * .22, .6, -.825], .085, 18), b.torus('black', .68 + i * .22, .6, -.825, .085, .012, 'z', 18), b.rod('redP', [.68 + i * .22, .6, -.82], [.68 + i * .22 + .05, .65, -.82], .005, 4); b.box('wood', .9, .2, .84, .8, .05, .06); for (let i = 0; i < 7; i++) b.rod('steel', [.58 + i * .1, .26, .82], [.58 + i * .1, .02 - (i % 3) * .05, .82], .014, 5);
  b.box('redS', 1.15, -.45, .62, .35, .08, .35); b.torus('alu', .9, .35, -.8, .13, .015, 'z', 16);
}
