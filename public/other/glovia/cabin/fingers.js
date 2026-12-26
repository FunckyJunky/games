// fingers.js: every finger lives by itself. createTouch() decides what each finger does (the same for all her bodies): loose and slow when she rests, quick when she talks, open when a hand
// moves, and now and then something small, such as tapping. createFingers() lays three joints in every finger of the two dolls; their shape stays the designer's. Tory has finger bones of her own.
import * as T from 'three'; import { mix, cl, ss, V } from './kit.js';
// for the hand at x > 0, index to little finger and then the thumb: knuckle, the two joints, the tip. The other hand is its mirror
const HANDS = {
  grace: [[[.2165, .9125, .107], [.2255, .8915, .1106], [.229, .8835, .1116], [.2325, .8765, .1126]], [[.2195, .9135, .0942], [.2239, .8885, .0947], [.2247, .8755, .0945], [.2252, .8608, .0942]], [[.22, .9125, .0803], [.2208, .8905, .0802], [.2178, .88, .0792], [.2146, .869, .0785]], [[.221, .9095, .066], [.218, .8975, .061], [.2164, .8905, .0593], [.2145, .883, .0575]], [[.19, .927, .093], [.181, .906, .0917], [.18, .899, .092], [.1795, .894, .095]]],
  doll: [[[.1935, .806, .044], [.196, .781, .0458], [.189, .761, .0472], [.1836, .7436, .047]], [[.1885, .807, .0265], [.1765, .7765, .0267], [.1675, .757, .0271], [.163, .7365, .0272]], [[.184, .806, .0105], [.164, .7832, .0088], [.153, .771, .0077], [.1472, .758, .0068]], [[.1875, .804, -.003], [.18, .786, -.0075], [.1735, .7745, -.009], [.1707, .763, -.01]], [[.173, .83, .056], [.1655, .806, .061], [.1642, .797, .0622], [.163, .789, .0648]]]
};
export const NF = 30;   // two hands, five fingers, three joints
/** c[hand][finger]: how far it bends more (+) or less (-) than at rest, in radians; w: how far it goes sideways. Hand 0 is at x < 0 */
export function createTouch() {
  const f = () => [0, 1].map(() => Array.from({ length: 5 }, () => ({ c: 0, v: 0, to: 0, w: 0, wt: 0, next: Math.random() }))), F = f(), was = [V(), V()], sp = [0, 0], p = V(), R = Math.random; let t = 0, live = 0, act = [null, null], at = [0, 0], wait = [3, 6], talk = 0;
  return { do(n, h = R() * 2 | 0) { act[h] = n; at[h] = t; }, c: F,
    /** voice 0..1, hands: where both are in the world, chest: her chest there (what matters is how a hand moves as seen from her) */ step(dt, voice, hands, chest) {
      t += dt; if (dt <= 0) return; talk += (cl(voice * 2.2) - talk) * (1 - Math.exp(-dt * (voice > .05 ? 9 : 1.6)));
      for (const h of [0, 1]) { p.copy(hands[h]); const e = chest.elements, x = p.x - e[12], y = p.y - e[13], z = p.z - e[14]; p.set(x * e[0] + y * e[1] + z * e[2], x * e[4] + y * e[5] + z * e[6], x * e[8] + y * e[9] + z * e[10]); const v = live ? Math.min(2, p.distanceTo(was[h]) / dt) : 0; was[h].copy(p); sp[h] += (cl((v - .06) / .7) - sp[h]) * (1 - Math.exp(-dt * (v > sp[h] ? 12 : 3)));
        if (!act[h] && (wait[h] -= dt * (1 + talk)) < 0) { act[h] = ['tap', 'tap', 'fold', 'stretch', 'one'][R() * 5 | 0]; at[h] = t; wait[h] = 5 + R() * 9; } const a = t - at[h], D = { tap: 2.4, fold: 2.8, stretch: 2, one: 1.6 }[act[h]] || 0; if (act[h] && a > D) act[h] = null; const env = act[h] ? ss(0, .35, a) * (1 - ss(D - .6, D, a)) : 0, busy = Math.max(talk, sp[h]);
        F[h].forEach((q, i) => { if ((q.next -= dt) < 0) { q.next = mix(1.1 + 1.9 * R(), .16 + .4 * R(), busy); q.to = (R() * 2 - 1) * mix(.17, .4, busy) + (busy > .3 ? .06 : .03); q.wt = (R() * 2 - 1) * mix(.03, .09, busy); }
          let g = q.to - .16 * sp[h]; g = mix(g, F[h][i == 4 ? 0 : i ? i - 1 : 1].c, i == 4 ? .1 : .22);   // a finger takes its neighbour along a little
          if (act[h] == 'tap' && i < 4) g += env * .42 * Math.max(0, Math.sin(a * 8.5 + i * .85)) - .12 * env; if (act[h] == 'fold') g += env * (.34 + .1 * (3 - i)) * ss(0, .5, a - i * .09); if (act[h] == 'stretch') g -= env * .32; if (act[h] == 'one' && i == (at[h] * 7 | 0) % 4) g -= env * .4;
          const k = mix(26, 120, Math.max(busy, act[h] == 'tap' ? .9 : 0)), n = dt > .025 ? 2 : 1, d = Math.min(dt, .06) / n; for (let s = 0; s < n; s++) { q.v = (q.v + (g - q.c) * k * d) * Math.exp(-1.7 * Math.sqrt(k) * d); q.c += q.v * d; } q.c = Math.max(-.42, Math.min(.85, q.c)); q.w += ((act[h] == 'stretch' ? env * (i == 4 ? .1 : (1.5 - i) * .09) : 0) + q.wt - q.w) * (1 - Math.exp(-dt * 6)); }); } live = 1; } };
}
/** the joints of the dolls: bones[first ...] */
export function createFingers(kind, bones, first) {
  const L = HANDS[kind], seg = L.map(q => [0, 1, 2].map(i => { const a = V(...q[i]), d = V(...q[i + 1]).sub(a), l = d.length(); return { a, d: d.divideScalar(l), l }; })), A = new T.Matrix4(), Rm = new T.Matrix4(), p = V(), u = V();
  const ax = L.map((q, i) => { const d = V(...q[3]).sub(V(...q[0])).normalize(), palm = i == 4 ? V(-.5, 0, -.85) : V(-1, 0, 0); return { bend: V().crossVectors(d, palm).normalize(), side: palm }; });
  return {
    weights(P, I, W) { for (let n = 0; n < P.count; n++) { let w = -1; for (let k = 0; k < 4; k++) if ((I.getComponent(n, k) == 4 || I.getComponent(n, k) == 6) && W.getComponent(n, k) > .6) w = I.getComponent(n, k); if (w < 0) continue; p.set(Math.abs(P.getX(n)), P.getY(n), P.getZ(n));
        let bd = 9, b = 0, bs = 0; seg.forEach((S, i) => { let at = 0; S.forEach((s, j) => { const r = u.copy(p).sub(s.a).dot(s.d), c = Math.max(j ? 0 : -.02, Math.min(s.l + (j == 2 ? .004 : 0), r)), D = u.copy(s.a).addScaledVector(s.d, c).distanceTo(p); if (D < bd) { bd = D; b = i; bs = at + c; } at += s.l; }); });
        const S = seg[b], e = b == 4 ? .007 : .0045, near = 1 - ss(.011, .016, bd), j0 = ss(-e, e, bs) * near, j1 = ss(S[0].l - .004, S[0].l + .004, bs), j2 = ss(S[0].l + S[1].l - .0035, S[0].l + S[1].l + .0035, bs); if (j0 <= 0) continue; const o = first + (w == 4 ? 0 : 15) + b * 3; I.setXYZW(n, w, o, o + 1, o + 2); W.setXYZW(n, 1 - j0, j0 * (1 - j1), j0 * j1 * (1 - j2), j0 * j1 * j2); } I.needsUpdate = W.needsUpdate = true; },
    step(B, touch) { for (const h of [0, 1]) { const m = h ? 1 : -1, M = B[h ? 6 : 4]; for (let i = 0; i < 5; i++) { const q = touch.c[h][i]; let par = M; for (let j = 0; j < 3; j++) { const X = bones[first + h * 15 + i * 3 + j].matrixWorld, a = seg[i][j].a, c = q.c * (i == 4 ? [.35, .6, .5] : [.75, 1.05, .7])[j];
            // the mirror image of a turn: the axis flips in y and z
            X.copy(par).multiply(A.makeTranslation(a.x * m, a.y, a.z)); if (!j && q.w) { u.copy(ax[i].side); X.multiply(Rm.makeRotationAxis(u.set(u.x, u.y * m, u.z * m), q.w * m)); } u.copy(ax[i].bend); X.multiply(Rm.makeRotationAxis(u.set(u.x, u.y * m, u.z * m), c)).multiply(A.makeTranslation(-a.x * m, -a.y, -a.z)); par = X; } } } }
  };
}
