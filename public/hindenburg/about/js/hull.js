// The ship from 23 pairs of numbers. HX, HR and the curve through them are the game's own (../../js/core.js);
// the drawing here is a small painter of its own, on a flat canvas.
export const HX = [2, 4, 10, 20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 226, 233, 239, 243, 245.5, 247];
export const HR0 = [0, .07, .17, .325, .52, .69, .82, .905, .957, .987, 1, 1, .99, .967, .932, .863, .725, .61, .475, .33, .205, .11, 0];
export const RINGS = [20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 233], RMAX = 20.6;
export function profile(HR = HR0) {
  const n = HX.length, d = [], m = [];
  for (let i = 0; i < n - 1; i++) d[i] = (HR[i + 1] - HR[i]) / (HX[i + 1] - HX[i]);
  m[0] = d[0]; m[n - 1] = d[n - 2];
  for (let i = 1; i < n - 1; i++) m[i] = d[i - 1] * d[i] <= 0 ? 0 : 2 * d[i - 1] * d[i] / (d[i - 1] + d[i]);
  return x => {
    if (x <= 2 || x >= 247) return 0;
    let i = 0; while (x > HX[i + 1]) i++;
    const h = HX[i + 1] - HX[i], t = (x - HX[i]) / h, t2 = t * t, t3 = t2 * t;
    return RMAX * ((2 * t3 - 3 * t2 + 1) * HR[i] + (t3 - 2 * t2 + t) * h * m[i] + (3 * t2 - 2 * t3) * HR[i + 1] + (t3 - t2) * h * m[i + 1]);
  };
}
const D = Math.PI / 180, COS = [], SIN = [];
for (let k = 0; k <= 36; k++) { COS[k] = -Math.cos((5 + 10 * k) * D); SIN[k] = Math.sin((5 + 10 * k) * D); }
const LIGHTER = (() => { const all = [3.2, 8, 14], b = [...RINGS, 244.5]; for (let i = 0; i < b.length - 1; i++) for (let k = 0; k < 3; k++) all.push(b[i] + (b[i + 1] - b[i]) * k / 3); all.push(244.5); return all; })();
const XS = [2, ...LIGHTER, 245.6, 246.4, 247];
const norm = a => { const l = Math.hypot(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; }, cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
export function camera(o, W, H) {
  const c = Math.cos(o.pitch), eye = [o.at[0] + o.dist * c * Math.cos(o.yaw), o.at[1] + o.dist * Math.sin(o.pitch), o.at[2] + o.dist * c * Math.sin(o.yaw)];
  const f = norm(sub(o.at, eye)), r = norm(cross(f, [0, 1, 0])), u = cross(r, f), k = o.k || Math.min(W, H * 2.2) * o.zoom, ox = W * (o.ox ?? .5), oy = H * (o.oy ?? .5);
  return { eye, p: q => { const v = sub(q, eye), z = Math.max(1, dot(v, f)); return [ox + dot(v, r) / z * k, oy - dot(v, u) / z * k, z]; } };
}
const step = (a, b, t) => Math.max(0, Math.min(1, (t - a) / (b - a)));
// s: how far it is built, 0 to 1. pal: colours from shade to light
export function drawShip(g, W, H, cam, { R, s = 1, pal, light = [.35, .8, .5], line, back, fins = true, edge }) {
  const C = camera(cam, W, H), P = C.p, L = norm(light), rings = step(0, .5, s) * LIGHTER.length, gird = 2 + step(.42, .66, s) * 245, skin = 2 + step(.62, 1, s) * 245, polys = [];
  const add = (pts, n, z) => { const q = pts.map(P); const m = pts[0].map((_, i) => pts.reduce((a, p) => a + p[i], 0) / pts.length); if (n) { if (dot(n, sub(C.eye, m)) <= 0) return; } polys.push([z ?? Math.hypot(...sub(C.eye, m)), q, n]); };
  // frame
  if (line && skin < 246) {
    const paths = [[], []], put = (a, b) => { const m = [0, a[1] + b[1], a[2] + b[2]], front = dot(m, sub(C.eye, a)) > 0; paths[+front].push(P(a), P(b)); };
    LIGHTER.forEach((x, i) => { if (i > rings || x < skin - 1) return; const r = R(x) * Math.min(1, rings - i); if (r < .3) return; const st = RINGS.includes(x) ? 1 : 2; for (let k = 0; k < 36; k += 1) { if (st == 2 && rings < LIGHTER.length && k % 2) continue; put([x, COS[k] * r, SIN[k] * r], [x, COS[k + 1] * r, SIN[k + 1] * r]); } });
    for (let i = 0; i < LIGHTER.length - 1; i++) { const a = LIGHTER[i], b = Math.min(LIGHTER[i + 1], gird); if (b <= a || b < skin) continue; const ra = R(a), rb = R(b); for (let k = 0; k < 36; k++) put([a, COS[k] * ra, SIN[k] * ra], [b, COS[k] * rb, SIN[k] * rb]); }
    paths.forEach((q, f) => { g.strokeStyle = f ? line : back; g.lineWidth = f ? 1.1 : .7; g.beginPath(); for (let i = 0; i < q.length; i += 2) { g.moveTo(q[i][0], q[i][1]); g.lineTo(q[i + 1][0], q[i + 1][1]); } g.stroke(); });
  }
  // skin, from the tail forward
  for (let i = 0; i < XS.length - 1; i++) { const a = XS[i], b = Math.min(XS[i + 1], skin); if (b - a < .01) break; const ra = R(a), rb = R(b); for (let k = 0; k < 36; k++) { const q = [[a, COS[k] * ra, SIN[k] * ra], [b, COS[k] * rb, SIN[k] * rb], [b, COS[k + 1] * rb, SIN[k + 1] * rb], [a, COS[k + 1] * ra, SIN[k + 1] * ra]]; const w = (10 + 10 * k) * D, n = norm([(ra - rb) / (b - a), -Math.cos(w), Math.sin(w)]); add(q, n); } }
  if (fins && skin > 60) for (let f = 0; f < 4; f++) { const u = [[1, 0], [0, 1], [-1, 0], [0, -1]][f], top = x => x < 15.6 ? 7.5 + (x - 14) / 1.6 * 14.1 : x < 35 ? 21.6 : 21.6 - (21.6 - R(53)) * Math.pow((x - 35) / 18, 1.7), at = (x, r) => [x, u[0] * r, u[1] * r], xs = [14, 15.6, 20, 25, 30, 35, 40, 44, 48, 51, 53]; const n = norm([0, Math.abs(u[1]) * .9, Math.abs(u[0]) * .9]); for (let i = 0; i < xs.length - 1; i++) { const a = xs[i], b = xs[i + 1], q = [at(a, R(a) * .97), at(b, R(b) * .97), at(b, Math.max(top(b), R(b) * .97)), at(a, Math.max(top(a), R(a) * .97))], m = q[0]; const side = dot(n, sub(C.eye, m)) > 0 ? 1 : -1; add(q, n.map(v => v * side)); } }
  if (fins && skin > 205) { const y1 = -R(204.5) + .5, y0 = y1 - 2.9, c = [[200, 1.1], [207.5, 1.3], [209.4, .6]]; for (let i = 0; i < 2; i++) for (const s of [-1, 1]) { const [a, w] = c[i], [b, v] = c[i + 1]; add([[a, y0, s * w * .8], [b, y0 + (i ? .5 : 0), s * v * .8], [b, y1, s * v], [a, y1, s * w]], norm([i ? .5 : 0, -.1, s])); } add([[200, y0, -.9], [207.5, y0, -1], [207.5, y0, 1], [200, y0, .9]], [0, -1, 0]); add([[209.4, y0 + .5, -.5], [209.4, y0 + .5, .5], [209.4, y1, .6], [209.4, y1, -.6]], [1, 0, 0]); }
  if (fins) for (const [x, a] of [[140, 62], [92, 42]]) if (skin > x + 4) for (const s of [-1, 1]) { const r = R(x) + 2.75, cy = -Math.cos(a * D) * r, cz = Math.sin(a * D) * r * s, st = [[-3.6, .15], [-2, 1], [.6, 1.35], [2.2, 1.1], [3, .3]]; for (let i = 0; i < 4; i++) for (let k = 0; k < 8; k++) { const A = k * Math.PI / 4, B = A + Math.PI / 4, [xa, ra] = st[i], [xb, rb] = st[i + 1], p = (x1, r1, t) => [x + x1, cy + Math.cos(t) * r1, cz + Math.sin(t) * r1]; add([p(xa, ra, A), p(xb, rb, A), p(xb, rb, B), p(xa, ra, B)], norm([(ra - rb) / (xb - xa), Math.cos(A + .39), Math.sin(A + .39)])); } }
  polys.sort((a, b) => b[0] - a[0]);
  for (const [, q, n] of polys) { const v = Math.max(0, Math.min(.9999, dot(n, L) * .5 + .5)), c = pal[v * pal.length | 0]; g.fillStyle = g.strokeStyle = c; g.beginPath(); q.forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.closePath(); g.fill(); g.lineWidth = edge ? .6 : .8; if (edge) g.strokeStyle = edge; g.stroke(); }
}
