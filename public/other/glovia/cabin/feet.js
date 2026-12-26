// feet.js: her feet. Every toe has two joints of its own (the bones are laid into the model as it is; its shape stays the designer's), so toes curl, spread their work and give way when she
// stands on them. TOES: for each toe where it begins and ends [x, z, x, z], for the foot at x > 0; the other foot is its mirror.
import * as T from 'three'; import { mix, cl, ss, V } from './kit.js';
const TOES = {
  grace: [[.028, .0042, .0295, .0311], [.0447, .0049, .0459, .0258], [.0554, .0025, .0573, .0203], [.0652, -.0039, .0669, .0096], [.074, -.0101, .0759, .0025]],
  doll: [[.0095, .0436, .0121, .074], [.0236, .0417, .0247, .061], [.0324, .0364, .0343, .0531], [.0407, .0305, .0428, .0429], [.0481, .021, .0502, .0333]],
  tory: [[.015, .1131, .0188, .1531], [.0369, .1119, .0359, .1531], [.0531, .1094, .0506, .1498], [.0694, .1056, .0656, .1398], [.0825, .1025, .0775, .129]]
};
export const NB = 20;   // two feet, five toes, two joints
export function createFeet(kind, bones, first) {
  const L = TOES[kind], Y = kind == 'tory' ? .013 : .01, top = kind == 'tory' ? .034 : .03, len = L.map(q => Math.hypot(q[2] - q[0], q[3] - q[1])), dir = L.map((q, i) => [(q[2] - q[0]) / len[i], (q[3] - q[1]) / len[i]]), mid = .5;
  const cur = [0, 1].map(() => L.map(() => [0, 0])), A = new T.Matrix4(), Rm = new T.Matrix4(), ax = V(), tr = (m, x, y, z) => m.multiply(A.makeTranslation(x, y, z));
  let t = 0, act = null, at = 0, next = 3; const ball = L.slice(0, 3).reduce((a, q) => a + q[1] / 3, 0), tip = L[0][3], up = V(), p = V();
  const o = {
    ball, tip, squeeze: 0,
    /** gives the front of a foot to its toes */
    weights(P, I, W) { for (let i = 0; i < P.count; i++) { let w = -1; for (let k = 0; k < 4; k++) if ((I.getComponent(i, k) == 9 || I.getComponent(i, k) == 12) && W.getComponent(i, k) > .6) w = I.getComponent(i, k); if (w < 0 || P.getY(i) > top) continue; const x = Math.abs(P.getX(i)), z = P.getZ(i); let b = 0, bd = 9, bs = 0;
      for (let j = 0; j < 5; j++) { const s = (x - L[j][0]) * dir[j][0] + (z - L[j][1]) * dir[j][1], c = cl(s, 0, 1), u = Math.max(0, Math.min(len[j], s)), d = Math.hypot(x - L[j][0] - dir[j][0] * u, z - L[j][1] - dir[j][1] * u); if (d < bd) { bd = d; b = j; bs = s; } }
      const a = ss(-.005, .005, bs), e = ss(len[b] * mid - .004, len[b] * mid + .004, bs), n = first + (w == 9 ? 0 : 10) + b * 2; I.setXYZW(i, w, n, n + 1, 0); W.setXYZW(i, 1 - a, a * (1 - e), a * e, 0); } },
    do(n) { act = n; at = t; o.side = -1; }, get act() { return act; },
    /** B: her bones; floor: how high the floor is; roll: how far each foot stands over on its toes */
    step(dt, B, floor, roll) {
      t += dt; if (o.quiet) act = null; else if (!act && (next -= dt) < 0) { const r = Math.random(); act = r < .45 ? 'curl' : r < .75 ? 'ripple' : r < .88 ? 'big' : 'stretch'; at = t; next = 5 + Math.random() * 9; o.side = Math.random() < .3 ? Math.random() * 2 | 0 : -1; }
      const a = t - at, dur = { curl: 2.6, ripple: 2.4, big: 1.8, stretch: 2.2 }[act] || 0; if (act && a > dur) act = null; const env = act ? ss(0, .55, a) * (1 - ss(dur - .7, dur, a)) : 0;
      for (const f of [0, 1]) { const M = B[f ? 12 : 9], s = f ? 1 : -1, h = p.set(L[1][0] * s, 0, ball).applyMatrix4(M).y - floor, e = M.elements, down = cl(1 - (h - .012) / .05) * cl((e[5] - .3) / .4), on = act && (o.side == null || o.side < 0 || o.side == f) ? env : 0;
        for (let j = 0; j < 5; j++) { let c = o.squeeze, sp = 0; if (act == 'curl') c = Math.max(c, on); if (act == 'ripple') c = Math.max(c, on * (.5 + .5 * Math.sin(a * 6.5 - (4 - j) * .75))); if (act == 'big') { c = j ? c + on * .35 : c - on * .9 * (.5 - .5 * Math.cos(a * 9)); } if (act == 'stretch') c -= on * .75;
          // in the air a toe rolls up as a whole; on the floor its first joint has to lift so that the tip can dig in. Where the foot tips over, the toes stay flat on the floor
          const w = c > 0 ? c : 0, g0 = c < 0 ? c * .5 : mix(.6, -.42, down) * w, g1 = c < 0 ? c * .1 : mix(1.05, 1.0, down) * w, q = cur[f][j], k = 1 - Math.exp(-dt * 14); q[0] += (g0 + sp - roll[f] * down - q[0]) * k; q[1] += (g1 - q[1]) * k;
          const x = L[j][0] * s, z = L[j][1], dx = dir[j][0] * s, dz = dir[j][1], n = first + f * 10 + j * 2, B0 = bones[n].matrixWorld, B1 = bones[n + 1].matrixWorld; ax.set(dz, 0, -dx); B0.copy(M); tr(B0, x, Y, z).multiply(Rm.makeRotationAxis(ax, q[0])); tr(B0, -x, -Y, -z);
          const mx = x + dx * len[j] * mid, mz = z + dz * len[j] * mid; B1.copy(B0); tr(B1, mx, Y - .001, mz).multiply(Rm.makeRotationAxis(ax, q[1])); tr(B1, -mx, -Y + .001, -mz); } }
    }
  }; return o;
}
/** how far a foot tips over so that its toes still reach the floor: A the height of the ankle, c the ankle in the model, z where the foot touches */
export const tipOver = (A, c, z) => { const r = z - c[2], l = Math.hypot(c[1], r); return Math.max(0, Math.atan2(r, c[1]) - Math.acos(Math.min(1, Math.max(.2, A / l)))); };

// ---- small things her legs do by themselves: she shifts her weight, taps a foot, stands on her toes, swings a leg, draws circles with an ankle
export function createLegs() {
  let n = null, at = 0, t = 0, next = 4, sd = 0, last = null; const add = (a, x, y, z) => { a[0] += x; a[1] += y; a[2] += z; };
  return { get now() { return n; }, do(k, side = 0) { n = k; at = t; sd = side; },
    /** pose is changed in place. c: { act, music: { p, e, n } | null, free: nothing else moves her now, feet } */
    step(dt, pose, c) {
      t += dt; const up = pose.y > .9, lie = Math.abs(pose.pel[0]) > .8, dang = ['rock', 'candles'].includes(c.act) || c.act == 'sofa' && pose.sL[1] < -.5 && pose.y < .7 && !lie;
      if (!c.free) { if (n && t - at > .5) n = null; next = Math.max(next, 3); }
      if (!n && c.free && (next -= dt) < 0) { const l = up ? ['shift', 'shift', 'tap', 'toes', 'behind'] : dang ? ['swing', 'ankle', 'tap', 'point', 'ankle'] : ['ankle', 'point']; let k; do k = l[Math.random() * l.length | 0]; while (k == last && l.length > 2); n = last = k; at = t; sd = Math.random() * 2 | 0; next = 4 + Math.random() * 8; if (k == 'point') c.feet?.do('curl'); if (k == 'toes') c.feet?.do('stretch'); }
      const M = c.music; if (M && c.act != 'dance' && !lie && !n) { const v = Math.exp(-M.p * 5) * (.35 + .65 * M.e); pose.eR = (pose.eR || 0) - .3 * (1 - v); }
      if (!n) return; const a = t - at, D = { shift: 6, tap: 3.6, toes: 3, behind: 5, swing: 5, ankle: 4.2, point: 3 }[n]; if (a > D) { n = null; return; }
      const u = ss(0, .7, a) * (1 - ss(D - .8, D, a)), R = sd ? 'R' : 'L', s = sd ? 1 : -1, tt = pose['t' + R] = [...pose['t' + R]], sh = pose['s' + R] = [...pose['s' + R]], k = (q, v) => { pose[q + R] = (pose[q + R] || 0) + v; };
      if (n == 'shift') { add(tt, .05 * s * u, 0, .2 * u); add(sh, 0, 0, -.24 * u); k('h', u); k('y', .25 * s * u); pose.pel[2] += .045 * s * u; pose.tor[2] -= .05 * s * u; pose.pel[1] -= .06 * s * u; }
      else if (n == 'tap') k('e', -.34 * u * (.5 - .5 * Math.cos(a * 11)));
      else if (n == 'toes') { pose.y += .028 * u; pose.hL = Math.max(pose.hL || 0, 2 * u); pose.hR = Math.max(pose.hR || 0, 2 * u); pose.tor[0] += .03 * u; }
      else if (n == 'behind') { add(tt, -.1 * s * u, 0, -.05 * u); add(sh, -.1 * s * u, 0, -.3 * u); k('h', 2 * u); k('y', .2 * s * u); }
      else if (n == 'swing') { add(sh, 0, 0, .32 * u * Math.sin(a * 3.6)); k('e', .22 * u * Math.sin(a * 3.6 - .8)); }
      else if (n == 'ankle') { k('e', .32 * u * Math.sin(a * 4.4)); k('y', .4 * u * Math.cos(a * 4.4)); if (dang) add(sh, 0, .0, .3 * u); }
      else if (n == 'point') { k('e', .55 * u); if (dang) add(sh, 0, .12 * u, .45 * u); }
    } };
}
