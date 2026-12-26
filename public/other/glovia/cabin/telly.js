// telly.js: the little television as a thing. She can pick it up by its sides, carry it, a bit wobbly because it is heavy, and put it down in a place where it stands well.
// The places are fixed, so that it is always straight and never in a wall. Everything that looks at the television asks here where it is.
import * as T from 'three'; import { mix, cl, ss, V } from './kit.js';
const P2 = Math.PI / 2, Si = Math.sin;
// where: [place of its foot x, y, z, the way it looks, the node next to it]
export const PLACES = { shelf: [-2.66, .645, -.86, P2, 'rec'], rug: [.86, .012, -.12, .75, 'rug'], sofa: [-.3, .012, -2.08, .7, 'sofaA'], bean: [-.42, .012, 2.34, .1, 'bean'] };
export function createTelly(K) {
  const { G, S, DO, her } = K, X = { at: 'shelf', pos: V(), busy: () => !!P }; let P = null, held = 0; const Q0 = new T.Quaternion(), p0 = V(), q1 = new T.Quaternion(), M4 = new T.Matrix4(), OFF = new T.Matrix4().makeTranslation(0, -.12, .36), s1 = V(), up = V(0, 1, 0);
  // a point that belongs to the television in its first place, moved along with it
  const rel = (x, z, w = PLACES[X.at]) => { const d = w[3] - P2, c = Math.cos(d), s = Si(d), a = x + 2.66, b = z + .86; return [w[0] + a * c + b * s, w[2] - a * s + b * c]; };
  const front = (w, d) => [w[0] + Si(w[3]) * d, w[2] + Math.cos(w[3]) * d, w[3] + Math.PI];
  function settle() { const w = PLACES[X.at]; G.position.set(w[0], w[1], w[2]); G.rotation.set(0, w[3], 0); X.pos.set(...(([x, z]) => [x, w[1] + .255, z])(rel(-2.47, -.81))); X.low = w[1] < .3; const [x, z] = X.low ? rel(-1.98, .06) : rel(-1.74, -.24); DO.bytv[3] = [x, z, 2.55 + w[3] - P2]; DO.bytv[1] = w[4]; K.dirty(6); }
  /** the camera for it: k is how far away, y the height above the screen */
  X.eye = (k, y, side) => { const [x, z] = rel(-2.47 + k, side); return [x, X.pos.y + y, z]; }; X.look = (dx, dy, z0) => { const [x, z] = rel(-2.47 + dx, z0); return [x, X.pos.y + dy, z]; };
  DO.tvup = ['', 'rec', '', [0, 0, 0], t => bend(P ? PLACES[P.from][1] : .6, ss(0, .7, t))]; DO.tvdown = ['', 'rec', '', [0, 0, 0], t => bend(P ? PLACES[P.to][1] : .6, ss(0, .6, t) * (1 - ss(1.3, 1.9, t)))];
  // down to where it stands, with both hands around it
  const bend = (y, u) => y > .3 ? { tor: [.22 * u, 0, 0], hd: [.18 * u, 0, 0], uL: [-.42, -.55, .8], fL: [.15, .1 - .2 * u, 1], uR: [.42, -.55, .8], fR: [-.15, .1 - .2 * u, 1] } : { y: mix(.97, .56, u), tor: [.75 * u, 0, 0], hd: [.1, 0, 0], tL: [-.2, mix(-1, -.2, u), .95 * u], sL: [-.02, -1, -.45 * u], tR: [.2, mix(-1, -.2, u), .95 * u], sR: [.02, -1, -.45 * u], uL: [-.36, -.85, .6], fL: [.1, -.6 * u, .9], uR: [.36, -.85, .6], fR: [-.1, -.6 * u, .9] };
  X.put = k => { if (!PLACES[k] || P) return false; X.at = k; settle(); return true; };
  X.carry = k => { if (!PLACES[k] || P || k == X.at || K.cant()) return false; P = { from: X.at, to: k, ph: 0, t: 0 }; const w = PLACES[X.at]; DO.tvup[1] = w[4]; DO.tvup[3] = front(w, w[1] > .3 ? .62 : .5); K.go('tvup', true); return true; };
  X.step = (d, pose) => { if (!P) return 0; P.t += d; S.idle = 0; let rate = 0; if (P.t > 45) { G.removeFromParent(); K.scene.add(G); X.at = P.to; P = null; held = 0; settle(); return 0; }
    if (P.ph == 0) { if (S.act == 'tvup' && S.seat > .9 && S.t > .9) { P.ph = 1; P.t0 = 0; p0.copy(G.position); Q0.copy(G.quaternion); K.click?.(); } else if (S.act != 'walk' && S.act != 'tvup') { P = null; return 0; } }
    else if (P.ph == 1) { P.t0 += d; held = ss(0, .8, P.t0); if (P.t0 > 1.1) { P.ph = 2; const w = PLACES[P.to]; DO.tvdown[1] = w[4]; DO.tvdown[3] = front(w, w[1] > .3 ? .62 : .5); K.go('tvdown', true); } }
    else if (P.ph == 2) { held = 1; if (S.act == 'tvdown' && S.seat > .9 && S.t > .5) { P.ph = 3; P.t0 = 0; p0.copy(G.position); Q0.copy(G.quaternion); } else if (S.act != 'walk' && S.act != 'tvdown') K.go('tvdown', true); }
    else { P.t0 += d; const w = PLACES[P.to], u = ss(0, .8, P.t0); G.position.lerpVectors(p0, s1.set(w[0], w[1], w[2]), u); G.quaternion.slerpQuaternions(Q0, q1.setFromAxisAngle(up, w[3]), u); K.dirty(2); if (P.t0 > 1.5) { const to = P.to; P = null; held = 0; X.at = to; settle(); K.click?.(); K.crackle(); K.done(to); } return 7; }
    if (P?.ph == 2) { const a = S.ph || 0, w = S.act == 'walk' ? 1 : 0, o = .03 * Si(a) * w; pose.uL = [-.34, -.72, .62]; pose.fL = [.12, .22 + o, 1]; pose.uR = [.34, -.72, .62]; pose.fR = [-.12, .22 - o, 1]; pose.tor = [-.13, .05 * Si(a) * w, .07 * Si(a) * w]; pose.hd = [.05, .16 * Si(a * .5) * w, -.05 * Si(a) * w]; rate = 8; }
    return rate; };
  X.after = d => { if (!P || !held || P.ph == 3) return; M4.copy(her.chest).multiply(OFF); M4.decompose(s1, q1, tmpS); q1.setFromAxisAngle(up, Math.atan2(M4.elements[8], M4.elements[10])); G.position.lerpVectors(p0, s1.setY(s1.y - .14), P.ph == 1 ? held : 1); if (P.ph == 1) G.quaternion.slerpQuaternions(Q0, q1, held); else G.quaternion.slerp(q1, 1 - Math.exp(-d * 14)); G.rotateZ(.05 * Si((S.ph || 0)) * held); K.dirty(2); }; const tmpS = V();
  settle(); return X;
}
