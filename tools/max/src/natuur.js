// natuur.js: everything loose in the room has weight. Cans fall and roll, and DOOS is a body too: he can walk off the desk if he learns how.
//   Natuur   the world: desk, floor, walls, bed, Max, the cans, the alarm clock, DOOS
//   Spieren  how DOOS learns to use the limbs he got. Trial and error: he changes how he pushes with each limb, keeps what brought him further,
//            and forgets it when he gets another body. Nothing about walking is built in: an untrained body flails and falls over
import * as C from 'cannon-es';
import * as T from 'three';
import { blik } from './kamer.js';
const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), Y = new C.Vec3(0, 1, 0);
export class Spieren {
  constructor(n) { this.n = n; this.t = 0; this.poging = 0; this.val = 0; this.p = null; this.kun = 0; this.proef = false; this.gen = Array.from({ length: n }, () => this.nieuw()); this.nu = this.gen.map((g) => ({ ...g })); this.start = null; }
  nieuw() { return { k: .3 + Math.random() * .4, r: (Math.random() - .5) * 5.4, f: Math.random() }; }
  /** 0 = no idea, 1 = he has it */
  get kunde() { return clamp(this.kun / .5, 0, 1); }
  /** a try is over (ver = metres a second in the right direction). Change one or two limbs, compare with what he could already do, keep it only if it is better */
  oordeel(ver, scheef) {
    const s = ver - scheef * .25; this.poging++; if (scheef > .8) this.val++; this.kun += (Math.max(0, ver) - this.kun) * .2;
    if (!this.proef) this.p = this.p === null ? s : this.p * .5 + s * .5; else if (s > this.p + .012) { this.p = s; this.gen = this.nu.map((g) => ({ ...g })); }
    this.proef = this.poging % 5 !== 0; this.nu = this.gen.map((g) => ({ ...g })); if (!this.proef || !this.n) return;
    for (let i = 0; i < (this.n > 4 && Math.random() < .5 ? 2 : 1); i++) { const g = this.nu[Math.floor(Math.random() * this.n)], u = Math.random(); if (u < .4) g.r += (Math.random() - .5) * 2.4; else if (u < .6) g.r = (Math.random() - .5) * 6; else if (u < .85) g.k = clamp(g.k + (Math.random() - .3) * .5, 0, 1); else g.f += (Math.random() - .5) * .6; }
  }
}
export class Natuur {
  constructor(scene, K) {
    const W = this.w = new C.World({ gravity: new C.Vec3(0, -9.82, 0) }); W.allowSleep = true; W.broadphase = new C.SAPBroadphase(W); W.solver.iterations = 6; W.defaultContactMaterial.friction = .38; W.defaultContactMaterial.restitution = .18; this.scene = scene; this.K = K; this.tik = 0; this.rest = 0; this.klank = () => {};
    const vast = (w, h, d, x, y, z) => { const b = new C.Body({ mass: 0, material: W.defaultMaterial, shape: new C.Box(new C.Vec3(w / 2, h / 2, d / 2)) }); b.position.set(x, y, z); W.addBody(b); return b; };
    vast(16, 1, 10, 0, -.5, 2); vast(2.5, .75, 1.15, .5, .375, .02).naam = 'bureau'; vast(16, 9, 1, 0, 4.5, -1.9); vast(1, 9, 10, -3.95, 4.5, 2); vast(1, 9, 10, 3.35, 4.5, 2); vast(16, 9, 1, 0, 4.5, 2.6); { const d = vast(14, .4, 7, 0, 4.63, 1.62); d.quaternion.setFromAxisAngle(new C.Vec3(1, 0, 0), -.46); } vast(4.4, 5, .8, 1.05, 2.5, -1.03);   // nothing may vanish behind the desk
    this.bed = vast(2.05, .44, .98, -2.2, .22, -.78); vast(.46, .03, .17, -.31, .765, .27).quaternion.setFromAxisAngle(Y, 1.02); vast(.18, .6, .18, 1.52, 1.05, -.32);
    this.max = new C.Body({ mass: 0, type: C.Body.KINEMATIC, shape: new C.Box(new C.Vec3(.24, .62, .24)) }); this.max.position.set(-.88, .66, -.04); W.addBody(this.max); this.maxLig = new C.Body({ mass: 0, shape: new C.Box(new C.Vec3(.9, .2, .34)) }); this.maxLig.position.set(-2.1, -5, -.6); W.addBody(this.maxLig);
    this.glad = new C.Material('doos'); W.addContactMaterial(new C.ContactMaterial(this.glad, W.defaultMaterial, { friction: 0, restitution: .15 })); this.los = []; this.blikken = []; this.doos = null; this.doel = 'blijf'; this.sp = new Spieren(0);
  }
  ligt(ja) { this.max.position.y = ja ? -5 : .66; this.maxLig.position.y = ja ? .6 : -5; }
  voeg(ob, vorm, massa, pos, q) { const b = new C.Body({ material: this.w.defaultMaterial, mass: massa, shape: vorm, linearDamping: .06, angularDamping: .22, allowSleep: true, sleepSpeedLimit: .12, sleepTimeLimit: .6 }); b.position.set(...pos); if (q) b.quaternion.copy(q); this.w.addBody(b); const o = { ob, b }; this.los.push(o); return o; }
  blik(i, x, y, z, v) { const g = new T.Group(), m = blik(i); m.position.y = -.081; g.add(m); this.scene.add(g); const o = this.voeg(g, this.canV ||= new C.Cylinder(.034, .034, .162, 7), .05, [x, y + .082, z]); if (v) { o.b.velocity.set(...v); o.b.angularVelocity.set(Math.random() * 14 - 7, Math.random() * 9, Math.random() * 14 - 7); }
    let t0 = 0; o.b.addEventListener('collide', (e) => { const s = Math.abs(e.contact.getImpactVelocityAlongNormal()); if (s > .7 && this.tik - t0 > .12) { t0 = this.tik; this.klank(Math.min(1, s / 4)); } }); this.blikken.push(o); if (this.blikken.length > 34) { const w = this.blikken.shift(); w.ob.removeFromParent(); this.w.removeBody(w.b); this.los.splice(this.los.indexOf(w), 1); } return o; }
  /** other laws of nature: weight 1 is ordinary, 0 floats, below 0 everything falls up */
  wet(zwaarte = 1) { this.zw = zwaarte; this.w.gravity.set(0, -9.82 * zwaarte, 0); for (const o of this.los) { o.b.wakeUp(); o.dam ??= o.b.linearDamping; o.b.linearDamping = zwaarte < .4 ? .45 : o.dam; if (zwaarte < .4) { o.b.velocity.y += .25 + Math.random() * .4; o.b.angularVelocity.set(Math.random() * 3 - 1.5, Math.random() * 3 - 1.5, Math.random() * 3 - 1.5); } } }
  /** any other loose thing: a box with weight around whatever it looks like */
  kist(ob, half, massa, pos, q) { const o = this.voeg(ob, new C.Box(new C.Vec3(...half)), massa, pos, q); o.b.linearDamping = .16; o.b.angularDamping = .35; ob.position.set(...pos); return o; }
  haalWeg(o) { const i = this.los.indexOf(o); if (i >= 0) this.los.splice(i, 1); this.w.removeBody(o.b); }
  /** something bumps the desk */
  dreun(n = 1) { for (const o of this.los) if (o.b.position.y > .7) { o.b.wakeUp(); o.b.velocity.y += (.7 + Math.random() * .9) * n; o.b.velocity.x += (Math.random() - .5) * .8 * n; o.b.velocity.z += (Math.random() - .35) * .7 * n; o.b.angularVelocity.x += (Math.random() - .5) * 7 * n; } if (this.doos && this.doos.position.y < 2) { this.doos.wakeUp(); this.doos.velocity.y += .5 * n; } }
  /** a new body for DOOS, where the old one stood */
  lijf(plek, half, leden, opBureau) {
    const oud = this.doos, m = clamp(half[0] * half[1] * half[2] * 60, 1.2, 14), b = new C.Body({ mass: m, shape: new C.Box(new C.Vec3(...half)), material: this.glad, linearDamping: .1, angularDamping: .5, allowSleep: false }); this.half = half; this.plek = plek;
    if (oud && !opBureau) { b.position.copy(oud.position); b.position.y += Math.max(.04, half[1] - this.oudH + .05); const f = oud.quaternion.vmult(new C.Vec3(0, 0, 1)); b.quaternion.setFromAxisAngle(Y, Math.atan2(f.x, f.z)); b.position.x = clamp(b.position.x, -3.3 + half[0], 2.7 - half[0]); b.position.z = clamp(b.position.z, -1.3 + half[2], 1.9); } else { b.position.set(.6, .78 + half[1], -.02); b.quaternion.setFromAxisAngle(Y, -.72); }
    if (oud) this.w.removeBody(oud); this.oudH = half[1]; this.doos = b; this.w.addBody(b); b.addEventListener('collide', (e) => { const s = Math.abs(e.contact.getImpactVelocityAlongNormal()); if (s > 1.4) this.klank(Math.min(1, s / 5), true); });
    if (leden !== this.sp.n || opBureau) this.sp = new Spieren(leden); this.sprong = 0; if (opBureau) this.doel = 'blijf'; for (const o of this.los) o.b.wakeUp();
  }
  waar() { const b = this.doos, o = b.quaternion.vmult(Y).y, p = b.position, h = p.y - this.half[1]; return { op: p.x > -.8 && p.x < 1.8 && Math.abs(p.z) < .62 && h > .55, scheef: 1 - o, x: p.x, y: p.y, z: p.z, bijMax: Math.hypot(p.x + (this.max.position.y < 0 ? 2 : .88), p.z) < 1 }; }
  toestand() { const w = this.waar(), S = this.sp, n = S.n, k = S.kunde; return `Je staat ${w.op ? 'op het bureau' : w.bijMax ? 'van het bureau af, vlak bij Max' : 'op de vloer, los van het bureau'}${w.scheef > .6 ? ' en je ligt OM' : w.scheef > .2 ? ' en je staat scheef' : ''}. ${n ? `Je hebt ${n} ${n === 1 ? 'lid' : 'leden'} waarmee je kunt duwen. ` : 'Je hebt niets om mee te lopen: je kunt hooguit schudden. '}${S.poging ? `Je hebt met dit lijf ${S.poging} keer geprobeerd te bewegen, bent ${S.val} keer omgegaan, en ${k < .2 ? 'je snapt er nog geen reet van' : k < .55 ? 'je begint het door te krijgen' : 'je kunt het nu best goed'}.` : 'Je hebt met dit lijf nog nooit bewogen.'}`; }
  richting() { const p = this.doos.position, m = this.max.position.y < 0 ? [-1.5, .4] : [-.75, .45], g = { max: m, weg: [2.3, 1.7], rand: [p.x, 1.5], blikken: p.y - this.half[1] > .5 ? [-.15, -.3] : [.2, 1.25], terug: [.6, 0], dans: [p.x + Math.sin(this.tik * 1.3), p.z + Math.cos(this.tik * 1.3)] }[this.doel]; if (!g) return null; const dx = g[0] - p.x, dz = g[1] - p.z, l = Math.hypot(dx, dz); return l < .16 ? null : [dx / l, dz / l, l]; }
  /** how far limb i swings now, in the room: forward, up. For the picture, from the same muscles that push */
  zwaai(i) { const g = this.sp.nu[i % Math.max(1, this.sp.n)], d = this.actief; if (!g || !d) return null; const a = (this.tik * 1.5 + g.f) * Math.PI * 2, c = Math.cos(g.r), s = Math.sin(g.r), v = -Math.cos(a) * g.k; return [(d[0] * c - d[1] * s) * v, Math.max(0, -Math.sin(a)) * g.k, (d[0] * s + d[1] * c) * v]; }
  contact() { return this.w.contacts.some((c) => c.bi === this.doos || c.bj === this.doos); }
  duw(h) {
    const b = this.doos, S = this.sp, d = this.actief; if (!d) { S.start = null; if (S.n) this.recht(b, .5); return; } const grond = this.grond;
    if (this.doel === 'terug' && !this.waar().op && grond && this.tik > this.sprong) { this.sprong = this.tik + 2.6; const top = Math.max(.35, .95 - (b.position.y - this.half[1])), v = Math.sqrt(2 * 9.82 * top) * (.55 + .5 * S.kunde), tt = v / 9.82 * 1.5; b.velocity.set((.6 - b.position.x) / tt, v, -b.position.z / tt); S.poging++; return; }
    if (this.doel === 'spring') { if (grond && this.tik > this.sprong) { this.sprong = this.tik + 1.1; b.velocity.y += 1.6 + S.kunde * 1.5; b.angularVelocity.y += (Math.random() - .5) * 4; } return; }
    if (!S.start) { S.start = [b.position.x, b.position.z, d[0], d[1]]; S.t = this.tik; }
    if (this.tik - S.t > 1.34) { const s = S.start, o = b.quaternion.vmult(Y).y; S.oordeel(((b.position.x - s[0]) * s[2] + (b.position.z - s[1]) * s[3]) / 1.34, 1 - o); S.start = null; }
    if (!S.n) { if (grond) { b.velocity.x += d[0] * .012; b.velocity.z += d[1] * .012; b.angularVelocity.y += Math.sin(this.tik * 31) * .3; } return; }
    this.recht(b, 1); if (!grond) return; const m = b.mass;
    S.nu.forEach((g, i) => { const p = Math.sin((this.tik * 1.5 + g.f) * Math.PI * 2); if (p < 0) return; const c = Math.cos(g.r), s = Math.sin(g.r), F = m * 12 * g.k * p / S.n, a = i / S.n * Math.PI * 2; b.applyForce(new C.Vec3((d[0] * c - d[1] * s) * F, F * .42, (d[0] * s + d[1] * c) * F), new C.Vec3(Math.cos(a) * this.half[0], -this.half[1] * .55, Math.sin(a) * this.half[2])); });
  }
  /** he likes to keep his face towards where he goes, and towards the room */
  draai(h) { const b = this.doos, f = b.quaternion.vmult(new C.Vec3(0, 0, 1)), d = this.actief && this.doel !== 'spring' ? this.actief : [0, 0], wil = Math.atan2(d[0] * .9 - (this.actief ? 0 : .5), 1 + Math.max(0, d[1]) * .4); let v = wil - Math.atan2(f.x, f.z); v = Math.atan2(Math.sin(v), Math.cos(v)); b.angularVelocity.y += (v * 2.6 - b.angularVelocity.y) * Math.min(1, h * 5); }
  /** limbs also help him up again */
  recht(b, n) { const u = b.quaternion.vmult(Y), a = u.cross(Y), k = b.mass * this.half[1] * this.half[1] * 34 * n * Math.min(1, .35 + this.sp.kunde); if (u.y < -.9) a.set(1, 0, 0); b.torque.x += a.x * k; b.torque.z += a.z * k; }
  stap(dt) {
    this.rest = Math.min(.05, this.rest + dt); const h = 1 / 72; while (this.rest >= h) { this.rest -= h; this.tik += h; const b = this.doos; this.actief = this.doel === 'blijf' ? null : this.doel === 'spring' ? [0, 1, 1] : this.richting(); if (this.actief) { this.grond = this.w.contacts.some((c) => c.bi === b || c.bj === b); this.duw(h); } else { if (this.sp) this.sp.start = null; if (this.sp.n && this.waar().scheef > .05) this.recht(b, .5); } const vast = this.contact(); b.linearDamping = !vast ? .1 : this.actief ? .88 : .985; if (this.sp.n && vast && this.doel !== 'dans') this.draai(h); this.w.step(h); if (this.actief) { const s = Math.hypot(b.velocity.x, b.velocity.z); if (s > .95 && this.grond) { b.velocity.x *= .95 / s; b.velocity.z *= .95 / s; } }
      const q = b.position; if (q.y < -.6 || q.y > 6 || !Number.isFinite(q.x)) { b.position.set(.2, 1.2, .9); b.velocity.setZero(); b.angularVelocity.setZero(); b.quaternion.setFromAxisAngle(Y, 0); } const v = b.velocity.length(); if (v > 6) b.velocity.scale(6 / v, b.velocity); }
    for (const { b } of this.los) if (b.position.y < -1 || b.position.y > 5 || !Number.isFinite(b.position.x)) { b.position.set(.9, 1.4, .9); b.velocity.setZero(); }
    for (const { ob, b } of this.los) { ob.position.copy(b.position); ob.quaternion.copy(b.quaternion); } const b = this.doos, o = b.quaternion.vmult(new C.Vec3(0, -this.half[1], 0)); this.plek.position.set(b.position.x + o.x, b.position.y + o.y, b.position.z + o.z); this.plek.quaternion.copy(b.quaternion);
  }
}
