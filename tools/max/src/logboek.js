// logboek.js: the monitor on the wall with everything DOOS has been. The newest one is large and lit, the others stand in a row like evidence.
import * as T from 'three';
import { canvas, asTexture } from '../kit/painter.js';
const W = 768, H = 512;
export class Logboek {
  constructor(scene) {
    this.c = canvas(W, H); this.t = asTexture(this.c); const g = new T.Group(); g.position.set(-1.72, 1.98, -1.35); scene.add(g); const m = (c) => new T.MeshStandardMaterial({ color: c, roughness: .85 }), zet = (geo, mat, x, y, z) => { const q = new T.Mesh(geo, mat); q.position.set(x, y, z); q.castShadow = q.receiveShadow = !mat.isMeshBasicMaterial; g.add(q); return q; };
    zet(new T.BoxGeometry(1.2, .83, .07), m('#3b3354'), 0, 0, 0); zet(new T.PlaneGeometry(1.1, .733), new T.MeshBasicMaterial({ map: this.t }), 0, .01, .037); zet(new T.BoxGeometry(.05, .02, .02), new T.MeshBasicMaterial({ color: '#7dff9a' }), .53, -.385, .037); zet(new T.TubeGeometry(new T.CatmullRomCurve3([new T.Vector3(.2, -.4, 0), new T.Vector3(.24, -.7, .01), new T.Vector3(.1, -1.1, 0), new T.Vector3(.2, -1.75, .02)]), 20, .011, 6), m('#2a2140'), 0, 0, 0);
    this.L = []; this.teken();
  }
  leeg() { this.L = []; this.teken(); }
  /** { naam, tijd, foto } ; without a photo it is an emergency stop */
  voeg(v) { const e = { ...v, beeld: null }; this.L.push(e); if (v.foto) { const i = new Image(); i.onload = () => { e.beeld = i; this.teken(); }; i.src = v.foto; } this.teken(); }
  cijfer(n) { const e = this.L[this.L.length - 1]; if (e && n >= 1 && n <= 10) { e.cijfer = (Math.round(n * 10) / 10).toFixed(1).replace('.', ','); this.teken(); } }
  teken() {
    const g = this.c.getContext('2d'), L = this.L; g.fillStyle = '#17112e'; g.fillRect(0, 0, W, H); const letter = '"Familjen Grotesk",system-ui,sans-serif', kort = (s, b) => { s = String(s); if (g.measureText(s).width <= b) return s; while (s.length > 1 && g.measureText(s + '…').width > b) s = s.slice(0, -1); return s.trim() + '…'; };
    g.textAlign = 'left'; g.textBaseline = 'alphabetic'; if (!L.length) { g.fillStyle = '#9dffce'; g.font = `700 44px ${letter}`; g.fillText('Nog niets veranderd', 40, 268); this.t.needsUpdate = true; return; }
    const tegel = (e, x, y, w, h, groot) => { g.fillStyle = e.foto ? '#3a2a63' : '#8d1a14'; g.fillRect(x, y, w, h); if (e.beeld) { const s = Math.max(w / e.beeld.width, h / e.beeld.height), iw = w / s, ih = h / s; g.drawImage(e.beeld, (e.beeld.width - iw) / 2, (e.beeld.height - ih) / 2, iw, ih, x, y, w, h); } else if (!e.foto) { g.fillStyle = '#ffc93c'; g.textAlign = 'center'; g.font = `700 ${groot ? 84 : 30}px "Bowlby One",Impact,sans-serif`; g.fillText('STOP', x + w / 2, y + h / 2 + (groot ? 30 : 11)); g.textAlign = 'left'; } g.strokeStyle = groot ? '#9dffce' : '#6b5a94'; g.lineWidth = groot ? 7 : 4; g.strokeRect(x, y, w, h); if (e.cijfer) { const r = groot ? 50 : Math.min(24, h * .24), cx = x + w - r * .95, cy = y + r * .95; g.fillStyle = parseFloat(e.cijfer) < 5.5 ? '#e6382c' : '#ffc93c'; g.beginPath(); g.arc(cx, cy, r, 0, 7); g.fill(); g.fillStyle = '#1f1433'; g.textAlign = 'center'; g.font = `700 ${r * .95}px ${letter}`; g.fillText(e.cijfer, cx, cy + r * .33); g.textAlign = 'left'; } };
    const nu = L[L.length - 1], oud = L.slice(0, -1), n = oud.length, gw = n ? 452 : 700, gh = n ? 339 : 400, gx = n ? 26 : 34; tegel(nu, gx, 26, gw, gh, true); g.fillStyle = '#ffb45e'; g.font = `700 40px ${letter}`; g.fillText(nu.tijd, gx, 26 + gh + 54); const tb = g.measureText(nu.tijd).width + 20; g.fillStyle = '#fff3dc'; g.fillText(kort(nu.naam, gw - tb), gx + tb, 26 + gh + 54);
    if (n) { const kol = n > 6 ? 3 : n > 3 ? 2 : 1, rij = Math.max(3, Math.ceil(n / kol)), vak = (W - 504 - 26) / kol, vh = (H - 52) / rij, S = oud.slice(-kol * rij); S.forEach((e, i) => { const x = 504 + (i % kol) * vak, y = 26 + Math.floor(i / kol) * vh; tegel(e, x, y, vak - 10, vh - (kol < 3 ? 40 : 10), false); if (kol < 3) { g.fillStyle = '#cfc3ea'; g.font = `700 ${kol === 1 ? 25 : 19}px ${letter}`; g.fillText(kort(e.naam, vak - 12), x, y + vh - 13); } }); }
    this.t.needsUpdate = true;
  }
}
