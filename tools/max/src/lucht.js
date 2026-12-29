// lucht.js: what hangs in the air. Dust in the light of the lamp and slow smoke; and while Claude writes, his real code drifting along the walls like a ghost.
import * as T from 'three';
import { canvas, asTexture } from '../kit/painter.js';
const los = (m) => { m.userData.style = { skip: true, lines: false, shadow: false }; m.userData.effect = true; m.castShadow = m.receiveShadow = false; return m; }, licht = (o) => ({ transparent: true, depthWrite: false, blending: T.AdditiveBlending, side: T.DoubleSide, ...o });
const wolk = (() => { const c = canvas(128), g = c.getContext('2d'), q = g.createRadialGradient(64, 64, 0, 64, 64, 64); q.addColorStop(0, 'rgba(255,255,255,1)'); q.addColorStop(.5, 'rgba(255,255,255,.35)'); q.addColorStop(1, 'rgba(255,255,255,0)'); g.fillStyle = q; g.fillRect(0, 0, 128, 128); return asTexture(c); })();
export class Lucht {
  constructor(scene, licht_) {
    const n = licht_ ? 45 : 110; this.p = new Float32Array(n * 3); this.z = Array.from({ length: n }, () => [Math.random() * 6 - 3.4, .3 + Math.random() * 2.3, Math.random() * 2.6 - 1.2, Math.random() * 9]); const g = this.g = new T.BufferGeometry(); g.setAttribute('position', new T.BufferAttribute(this.p, 3)); this.stof = los(new T.Points(g, new T.PointsMaterial({ map: wolk, size: .022, color: '#ffe2b0', opacity: .75, ...licht({}) }))); this.stof.frustumCulled = false; scene.add(this.stof);
    this.kegel = los(new T.Mesh(new T.ConeGeometry(.62, .95, 24, 1, true), new T.MeshBasicMaterial({ color: '#ffb45e', opacity: .07, ...licht({}) }))); this.kegel.position.set(1.17, .97, -.2); this.kegel.rotation.z = -.28; scene.add(this.kegel);
    this.rook = Array.from({ length: licht_ ? 3 : 6 }, (_, i) => { const m = los(new T.Mesh(new T.PlaneGeometry(2.6, 1.1), new T.MeshBasicMaterial({ map: wolk, color: '#a99bff', opacity: .06, ...licht({}) }))); m.position.set(i * 1.3 - 3, 1.5 + (i % 3) * .35, -.9 + (i % 2) * .5); scene.add(m); return m; });
  }
  frame(t, dag, vuur) { const p = this.p; this.z.forEach(([x, y, z, s], i) => { p[i * 3] = x + Math.sin(t * .13 + s) * .35; p[i * 3 + 1] = .2 + ((y + t * .018 + s) % 2.5); p[i * 3 + 2] = z + Math.cos(t * .11 + s) * .25; }); this.g.attributes.position.needsUpdate = true; this.kegel.material.opacity = .075 * (1 - dag * .8) * vuur; this.rook.forEach((m, i) => { m.position.x = ((i * 1.4 + t * .035) % 7) - 3.6; m.material.opacity = (.05 + .02 * Math.sin(t * .3 + i)) * (1 - dag * .5); }); }
}
export class Spook {
  constructor(scene) { this.kracht = 0; this.aan = false; this.regels = []; this.L = [[2.75, -1.2, 1.5], [1.35, -1.22, 1.2], [2.25, -.75, 1.25], [1.0, -1.18, 1.05], [1.75, .15, 1.0], [2.5, .5, 1.35], [.55, .9, .9]].map(([y, z, s], i) => { const c = canvas(1024, 112), m = los(new T.Mesh(new T.PlaneGeometry(2.3 * s, .2516 * s), new T.MeshBasicMaterial({ map: asTexture(c), opacity: 0, ...licht({}) }))); m.visible = false; m.renderOrder = 5; scene.add(m); return { m, c, y, z, x: 3.4 - i * 1.15, v: .16 + (i * 37 % 10) * .018, i }; }); }
  /** the text as far as it has come */
  tekst(s) { this.regels = String(s).split('\n').map((x) => x.trim()).filter((x) => x.length > 8).slice(-40); }
  schrijf(q) { const g = q.c.getContext('2d'); g.clearRect(0, 0, 1024, 112); const r = this.regels, s = r.length ? r[Math.max(0, r.length - 1 - Math.floor(Math.random() * Math.min(12, r.length)))].slice(0, 46) : ['verbinden met de cloud…', 'Claude leest de prompt', 'wie was DOOS ook alweer', '…'][q.i % 4]; g.font = '700 44px "JetBrains Mono",ui-monospace,monospace'; g.shadowColor = '#9dffce'; g.shadowBlur = 16; g.fillStyle = q.i % 3 === 1 ? '#ffb45e' : '#9dffce'; g.fillText(s, 14, 70); q.m.material.map.needsUpdate = true; }
  frame(t, dt) { this.kracht += ((this.aan ? 1 : 0) - this.kracht) * Math.min(1, dt * 1.4); const k = this.kracht; for (const q of this.L) { const m = q.m; m.visible = k > .01; if (!m.visible) { q.vers = false; continue; } if (!q.vers) { q.vers = true; this.schrijf(q); } q.x -= q.v * dt; if (q.x < -4.2) { q.x = 3.6; this.schrijf(q); } if (Math.random() < dt * .22) this.schrijf(q); m.position.set(q.x, q.y + Math.sin(t * .7 + q.i) * .07, q.z); m.rotation.set(0, Math.sin(t * .23 + q.i) * .16, Math.sin(t * .31 + q.i * 2) * .035); m.material.opacity = k * (.34 + .16 * Math.sin(t * 2.1 + q.i * 1.7)) * (Math.random() < .03 ? .2 : 1) * Math.min(1, (3.6 - q.x) * 1.2, (q.x + 4.2) * 1.2); } }
}
/** when DOOS glitches badly, the picture itself tears along: slices of the real picture shoved aside, colour stripes, snow */
export class Scheur {
  constructor(el, bron) { this.el = el; this.b = bron; this.g = el.getContext('2d'); this.leeg = true; this.tot = 0; }
  frame(now, onrust) {
    const { el, g, b } = this; if (onrust < .3 || (now > this.tot && Math.random() > onrust * .3)) { if (!this.leeg && now > this.tot) { g.clearRect(0, 0, el.width, el.height); this.leeg = true; } return; } if (now > this.tot) this.tot = now + 60 + Math.random() * 130;
    const w = Math.min(960, b.width >> 1), h = Math.round(w * b.height / b.width), s = b.width / w; if (el.width !== w || el.height !== h) { el.width = w; el.height = h; } g.clearRect(0, 0, w, h); this.leeg = false;
    for (let i = 0, n = 2 + onrust * 9; i < n; i++) { const y = Math.random() * h, d = (3 + Math.random() * 34) * (h / 540), o = (Math.random() - .5) * w * .13 * onrust; g.drawImage(b, 0, y * s, b.width, d * s, o, y, w, d); if (Math.random() < .55) { g.globalCompositeOperation = 'lighter'; g.globalAlpha = .45; g.fillStyle = Math.random() < .5 ? '#ff2b5e' : '#15c9ff'; g.fillRect(o > 0 ? 0 : w * .2, y, w * (.3 + Math.random() * .6), Math.max(1.5, d * .16)); g.globalAlpha = 1; g.globalCompositeOperation = 'source-over'; } }
    g.fillStyle = 'rgba(255,243,220,.5)'; for (let i = 0; i < onrust * 130; i++) g.fillRect(Math.random() * w, Math.random() * h, 1 + Math.random() * 5, 1.4);
  }
}
