// chest.js: makes Tory's chest smaller, 0 (as the model is) to 1. Her body and every piece of clothing over it get the same soft push, so that nothing pokes through. Worked out from the model each time.
import * as T from 'three'; import { ss, V } from './kit.js';
export function push(k, p) {
  const s = p[0] < 0 ? -1 : 1, ax = Math.abs(p[0]), dx = ax - .047, dy = p[1] - 1.262, dz = p[2] - .062, d = Math.sqrt(dx * dx + dy * dy * .8 + dz * dz), w = (1 - ss(.03, .086, d)) * ss(.0, .045, p[2]) * k; if (w <= 0) return p;
  return [s * Math.max(0, ax - dx * .2 * w), p[1] - dy * .26 * w, p[2] - Math.max(0, p[2] - .046) * .74 * w];
}
export function createChest(parts) {
  const L = ['body_dress', 'body_suit', 'dress', 'bodice', 'coat', 'shirt', 'straps'].map(k => { const g = parts[k].geometry, p = g.attributes.position, n = g.attributes.normal, N = new Float32Array(p.count * 3); for (let i = 0; i < p.count; i++) { N[i * 3] = n.getX(i); N[i * 3 + 1] = n.getY(i); N[i * 3 + 2] = n.getZ(i); } return { g, P: p.array.slice(), N }; }); let was = 0;
  return k => { k = Math.max(0, Math.min(1, +k || 0)); if (k == was) return; was = k; const n = V(), t = V(), b = V(), A = V(), B = V(), e = 6e-4;
    for (const { g, P, N } of L) { const q = g.attributes.position, m = N.slice(); for (let i = 0; i < P.length; i += 3) { const p = [P[i], P[i + 1], P[i + 2]], r = push(k, p); q.array.set(r, i); if (r === p) continue; n.set(N[i], N[i + 1], N[i + 2]); t.set(Math.abs(n.y) < .9 ? 0 : 1, Math.abs(n.y) < .9 ? 1 : 0, 0).cross(n).normalize(); b.crossVectors(n, t); const r1 = push(k, [p[0] + t.x * e, p[1] + t.y * e, p[2] + t.z * e]), r2 = push(k, [p[0] + b.x * e, p[1] + b.y * e, p[2] + b.z * e]); A.set(r1[0] - r[0], r1[1] - r[1], r1[2] - r[2]); B.set(r2[0] - r[0], r2[1] - r[1], r2[2] - r[2]); A.cross(B); if (A.lengthSq() > 0) n.copy(A.normalize()); m.set([n.x, n.y, n.z], i); } q.needsUpdate = true; g.setAttribute('normal', new T.BufferAttribute(m, 3)); } };
}
