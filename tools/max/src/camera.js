// camera.js: the cameraman. He is never still, but whatever he does, Max and DOOS stay in the picture, tentacles and all.
//   He picks an angle (towards the face of whoever speaks, always drifting a little). From that angle it is worked out exactly how close he may stand so that
//   every point that has to be seen falls inside the safe part of the screen: clear of the subtitles, and of the code while Claude writes.
//   What is left over he uses to creep in on the speaker. If something suddenly grows or runs, he steps back at once.
//   He does not follow every twitch of a body with physics: he watches a calm version of it, and only what really moves takes him along.
import * as T from 'three';
const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), golf = (t, s) => Math.sin(t * 1.13 + s) * .5 + Math.sin(t * 2.37 + s * 2.1) * .3 + Math.sin(t * 4.9 + s * .7) * .2;
const OP = new T.Vector3(0, 1, 0);
export class Cameraman {
  constructor(cam) { this.cam = cam; this.f = new T.Vector3(); this.r = new T.Vector3(); this.u = new T.Vector3(); this.pos = new T.Vector3(); this.aan = false; this.az = this.el = this.vaz = this.vel = this.bij = 0; this.sinds = 0; this.wie = ''; this.basis = 0; this.fase = 0; this.dicht = 1.2; this.mee = 0; this.wil = new T.Vector3(); this.v2 = new T.Vector3(); this.anker = []; this.kalm = []; this.wacht_ = []; this.v = new T.Vector3(); }
  /** takes over from wherever the camera is now */
  neem() { const d = this.cam.getWorldDirection(this.v); this.az = Math.atan2(-d.x, -d.z); this.el = Math.asin(clamp(-d.y, -1, 1)); this.vaz = this.vel = 0; this.pos.copy(this.cam.position); this.aan = true; this.sinds = 0; this.heel = 0; this.anker.length = 0; this.dicht = 1.2; this.mee = 0; }
  /** the points at rest: within a few centimetres nothing happens, beyond that they come along softly. kalm frames the picture, wacht_ (quicker) guards the edge */
  rust(P, dt) { const A = this.anker, nieuw = A.length !== P.length; P.forEach((p, i) => { if (nieuw) { A[i] = p.clone(); this.kalm[i] = p.clone(); this.wacht_[i] = p.clone(); return; } const d = this.v.subVectors(p, A[i]), l = d.length(); if (l > .05) A[i].addScaledVector(d, (l - .05) / l); this.kalm[i].lerp(A[i], 1 - Math.exp(-dt * 3.2)); this.wacht_[i].lerp(A[i], 1 - Math.exp(-dt * 11)); }); A.length = P.length; return this.kalm; }
  /** where may the camera be, looking along f, so that all points fall within the limits (tangents: left, right, down, up)? */
  ruimte(P, L) { let a1 = -1e9, a2 = 1e9, b1 = -1e9, b2 = 1e9; for (const p of P) { const a = p.dot(this.r), b = p.dot(this.u), d = p.dot(this.f); a1 = Math.max(a1, a - L[1] * d); a2 = Math.min(a2, a + L[0] * d); b1 = Math.max(b1, b - L[3] * d); b2 = Math.min(b2, b + L[2] * d); } return { diep: Math.min((a2 - a1) / (L[0] + L[1]), (b2 - b1) / (L[2] + L[3])), a1, a2, b1, b2 }; }
  /** from which side does it all fit best? In a narrow window a view along the room brings bed and desk close together */
  hoek(P, L, nu) { let best = nu, laagst = 1e9, blijf = 1e9; const f = this.f.clone(), r = this.r.clone(), u = this.u.clone(), e = .16; for (let a = -1.05; a <= .8; a += .15) { this.f.set(-Math.sin(a) * Math.cos(e), -Math.sin(e), -Math.cos(a) * Math.cos(e)); this.r.set(Math.cos(a), 0, -Math.sin(a)); this.u.crossVectors(this.r, this.f); if (this.u.y < 0) this.u.negate(); const q = this.ruimte(P, L), m = P.reduce((s, p) => s + p.dot(this.f), 0) / P.length, d = Math.max(3.2, m - q.diep) * (1 + .1 * Math.abs(a) + .1 * Math.abs(a - nu)); if (Math.abs(a - nu) < .08) blijf = Math.min(blijf, d); if (d < laagst) { laagst = d; best = a; } } this.f.copy(f); this.r.copy(r); this.u.copy(u); return laagst < blijf * .96 ? best : nu; }   // not back and forth between two that are as good
  /** o: t, dt, P points that must be seen, S the speaker's place, wie, bed, code (panel open), prompt, loopt (DOOS walks), stoot, tilt, rustig */
  frame(o) {
    const { t, cam = this.cam } = { ...o }, dt = o.dt, a = cam.aspect, staand = a < .8, ty = Math.tan(cam.fov * Math.PI / 360), tx = ty * a, rust = o.rustig ? .25 : 1; if (!this.aan) this.neem(); const P = this.rust(o.P, dt);
    if (o.wie !== this.wie) { this.wie = o.wie; this.sinds = 0; } this.sinds += dt;
    if ((this.wacht = (this.wacht || 0) - dt) <= 0) { this.wacht = 1.2; this.basis = this.hoek(P, staand ? [tx * .9, tx * .9, ty * .62, ty * .86] : [tx * .9, tx * .9, ty * .7, ty * .9], this.basis); }
    // the angle: each looks at the other, so the face of Max is seen from the right and that of DOOS from the left
    const zwaai = (o.wie === 'max' ? .3 : o.wie === 'doos' ? -.36 : 0) * (staand ? .6 : 1) * rust, az = this.basis + zwaai * (staand ? .5 : 1) + golf(t * .21, 1) * .16 * rust, el = .13 + (o.bed ? .08 : 0) + (o.laag ? .1 : 0) + golf(t * .17, 4) * .055 * rust, w = 1.25;
    const vrij = (x) => { if (!o.kop) return x; const nul = Math.atan2(o.kop.x - o.doos.x, o.kop.z - o.doos.z); for (const n of [nul, nul + Math.PI, nul - Math.PI]) if (Math.abs(x - n) < 1.22) x = this.az < n ? n - 1.22 : n + 1.22; return clamp(x, -1.2, 1.2); };   // never one in front of the other
    const az0 = this.az; this.vaz += ((vrij(az) - this.az) * w * w - this.vaz * 2 * w) * dt; this.az += this.vaz * dt; this.vel += ((el - this.el) * w * w - this.vel * 2 * w) * dt; this.el += this.vel * dt;
    // he walks around them instead of turning on his heels
    this.v.set(0, 0, 0); for (const p of P) this.v.add(p); this.v.multiplyScalar(1 / P.length); this.pos.sub(this.v).applyAxisAngle(OP, this.az - az0).add(this.v);
    const c = Math.cos(this.el); this.f.set(-Math.sin(this.az) * c, -Math.sin(this.el), -Math.cos(this.az) * c); this.r.set(Math.cos(this.az), 0, -Math.sin(this.az)); this.u.crossVectors(this.r, this.f).negate(); if (this.u.y < 0) this.u.negate();
    const L = staand ? [tx * .94, tx * .94, ty * .62, ty * (o.code || o.prompt ? .42 : .86)] : [tx * .94, tx * (o.code ? .5 : .94), ty * .7, ty * .93];
    // creep in while somebody talks, then breathe out again
    const s = this.sinds, traag = 1 - Math.exp(-dt * 2.2), dicht = this.dicht += ((o.span ? 1.2 - .24 * (1 - Math.exp(-o.span * .55)) : o.wie ? 1.24 - .23 * (1 - Math.exp(-s * .32)) + (s > 9 ? .07 * (1 - Math.cos((s - 9) * .3)) : 0) : 1.17 + .07 * Math.sin(t * .23)) - this.dicht) * traag, span = o.span ? 1 - Math.exp(-o.span * .7) : 0, K = L.map((x) => x / dicht), A = this.ruimte(P, K), diep = A.diep, B = this.ruimte(P, L);
    const midden = (lo, hi, wil) => (lo > hi ? (lo + hi) / 2 : clamp(wil, lo, hi)), ax = B.a1 + L[1] * diep, bx = B.a2 - L[0] * diep, ay = B.b1 + L[3] * diep, by = B.b2 - L[2] * diep;
    // when the word passes from one to the other he slides over, he does not jerk
    this.wil.lerp(o.S || this.v2.set(0, 0, 0).addScaledVector(this.r, (ax + bx) / 2).addScaledVector(this.u, (ay + by) / 2), traag); this.mee += ((o.S ? .65 + span * .25 : 0) - this.mee) * traag;
    // the speaker nearer the middle, as far as the other one allows it
    let x = midden(ax, bx, (ax + bx) / 2 * (1 - this.mee) + this.wil.dot(this.r) * this.mee), y = midden(ay, by, (ay + by) / 2), z = diep; const k = 1 - Math.exp(-dt * 2.4), q = this.pos; let px = q.dot(this.r), py = q.dot(this.u), pz = q.dot(this.f); px += (x - px) * k; py += (y - py) * k; pz += (z - pz) * k;
    // the promise: nobody falls off the screen, however fast things go
    const H = [tx * (staand ? .9 : .93), tx * (staand ? .9 : .93), ty * .86, ty * .93], C = this.ruimte(this.wacht_, H), vlug = (this.heel = Math.min(1, (this.heel || 0) + dt * .8)) > .98 ? 1 : 1 - Math.exp(-dt * 12); if (pz > C.diep) pz += (C.diep - pz) * vlug; const h1 = C.a1 + H[1] * pz, h2 = C.a2 - H[0] * pz, v1 = C.b1 + H[3] * pz, v2 = C.b2 - H[2] * pz; px += (midden(h1, h2, px) - px) * vlug; py += (midden(v1, v2, py) - py) * vlug;
    q.set(0, 0, 0).addScaledVector(this.r, px).addScaledVector(this.u, py).addScaledVector(this.f, pz); cam.position.copy(q); if (cam.position.y < .22) cam.position.y = .22;
    // in the hand: a breath when it is quiet, a bit looser when he has to follow DOOS. The phase is added up: t * snel would leap as soon as snel changes, further the longer the night lasts
    this.bij += ((o.loopt ? 1 : 0) - this.bij) * (1 - Math.exp(-dt * 1.8)); const h = rust * (.0022 + this.bij * .003) + (o.rustig ? 0 : o.stoot * .012), snel = 1 + this.bij * .8 + o.stoot * 4, ph = this.fase += dt * snel; cam.up.set(0, 1, 0); cam.lookAt(this.v.copy(cam.position).add(this.f)); cam.rotateX(golf(ph, 2) * h); cam.rotateY(golf(ph, 7) * h); cam.rotateZ(golf(ph * .7, 5) * h * .8 + (o.tilt || 0));
  }
}
