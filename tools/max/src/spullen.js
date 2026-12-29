// spullen.js: what stays behind. A body of DOOS passes, but things that came out of it can stay in the room: a kitchen, a lamp made of teeth, a trampoline.
//   ding   made by Claude in the same language as DOOS's body. It has a name and a place, it lives on (its tick goes on running), it has weight, and it can be
//          pushed over, rewritten or wrecked. This browser remembers them, so the next night they are still there. Only the red button clears the room.
//   brok   a piece that breaks off when DOOS changes or when a ding is wrecked. Pieces lie about until there are too many
import * as T from 'three';
import { Lichaam } from './lichaam.js';
const MAX = 8, NAAM = 'max-kamer', V = T.Vector3, r = Math.random;
// where things can stand, and how large they may become there: [x, z, height of the floor, widest, highest, deepest]
const PLEK = { vloer: [[2.45, .1, 0, 1, 1.5, .8], [-1.45, 1.05, 0, .75, .62, .6], [2.3, 1.15, 0, .85, .75, .7], [.75, 1.3, 0, .8, .5, .6], [-2.75, .75, 0, .8, .8, .7], [-.4, 1.45, 0, .7, .45, .6]], bureau: [[1.18, .3, .75, .34, .42, .3], [.12, -.3, .75, .36, .5, .26], [1.1, -.35, .75, .34, .5, .26], [-.02, .42, .75, .26, .26, .2]], muur: [[2.05, -1.22, 1.35, .8, .8, .3], [-2.75, -1.22, 1.15, .7, .6, .3], [.2, -1.22, .95, .6, .4, .25]], plafond: [[1.75, .2, 2.32, .62, .66, .6], [-.1, .35, 2.38, .5, .5, .5], [-1.9, .6, 2.35, .5, .6, .5]] };
export class Spullen {
  constructor(scene, N) { this.scene = scene; this.N = N; this.L = []; this.brok = []; this.teken = 0; }
  /** makes a thing and puts it somewhere free. The same name again: it is replaced where it stood */
  zet({ naam, plek, code, tijd = '', bij = '', i: wens = -1, kind = null }, stil = false) {
    naam = String(naam).slice(0, 60); plek = PLEK[plek] ? plek : 'vloer'; const oud = this.L.find((d) => d.naam.toLowerCase() === naam.toLowerCase()), L = new Lichaam(code, 1, 'ding'); let i = oud && oud.plek === plek ? oud.i : PLEK[plek][wens] && !this.L.some((d) => d.plek === plek && d.i === wens) ? wens : -1; if (oud) this.weg(oud);
    if (i < 0) { const vrij = PLEK[plek].map((_, k) => k).filter((k) => !this.L.some((d) => d.plek === plek && d.i === k)); if (vrij.length) i = vrij[plek === 'vloer' && r() < .5 ? 0 : Math.floor(r() * vrij.length)]; else { const o = this.L.find((d) => d.plek === plek); i = o.i; this.sloop(o.naam); } } while (this.L.length >= MAX) this.sloop(this.L[0].naam);
    const [x, z, y, w, h, d] = PLEK[plek][i], b = new T.Box3().setFromObject(L.group), m = b.getSize(new V()), c = b.getCenter(new V()), s = Math.min(.5, w / Math.max(.05, m.x), h / Math.max(.05, m.y), d / Math.max(.05, m.z)), P = new T.Group(); L.group.scale.setScalar(s); L.group.position.set(-c.x * s, -c.y * s, -c.z * s); P.add(L.group); this.scene.add(P);
    const half = [m.x * s / 2, m.y * s / 2, m.z * s / 2].map((q) => Math.max(.02, q)), e = { kind, naam, plek, i, code, tijd, bij, L, P, s, kom: stil ? 1 : 0, los: null, vast: plek === 'muur' || plek === 'plafond' }; if (e.vast) P.position.set(x, plek === 'muur' ? y + half[1] : y - half[1], z + (plek === 'muur' ? half[2] : 0)); else { e.los = this.N.kist(P, half, Math.min(9, Math.max(.4, half[0] * half[1] * half[2] * 90)), [x, y + half[1] + (stil ? .01 : .35), z]); }
    this.L.push(e); this.bewaar(); return e;
  }
  weg(e) { const k = this.L.indexOf(e); if (k >= 0) this.L.splice(k, 1); if (e.los) this.N.haalWeg(e.los); e.L.dispose(); e.P.removeFromParent(); this.bewaar(); }
  zoek(naam) { const n = String(naam || '').toLowerCase().trim(); return n ? this.L.find((d) => d.naam.toLowerCase() === n) || this.L.find((d) => d.naam.toLowerCase().includes(n) || n.includes(d.naam.toLowerCase())) : null; }
  /** wrecked: it bursts into its own parts */
  sloop(naam) { const e = this.zoek(naam); if (!e) return false; this.breek(e.L, 9, 2.2, 7 + r() * 4); this.weg(e); this.N.dreun(.5); return true; }
  /** somebody kicks it */
  duw(naam) { const e = this.zoek(naam); if (!e) return false; if (!e.los) return this.sloop(naam); const b = e.los.b, m = this.N.doos.position; b.wakeUp(); const dx = b.position.x - m.x, dz = b.position.z - m.z, l = Math.hypot(dx, dz) || 1; b.velocity.set(dx / l * 1.6, 2.2, dz / l * 1.2 + .3); b.angularVelocity.set(r() * 8 - 4, r() * 5 - 2.5, r() * 10 - 5); return true; }
  /** solid parts of a body come loose where they are. n: how many, v: how wildly, leef: seconds until they are gone (0: they stay until there are too many) */
  breek(L, n, v, leef = 0) {
    const b = new T.Box3(), m = new V(), c = new V(), q = new T.Quaternion(), sc = new V(); L.group.updateWorldMatrix(true, true); const K = L.parts.filter((p) => p.kids.isMesh && !p.p.points && !p.kids.material.map && p.node.visible).map((p) => { b.setFromObject(p.kids); b.getSize(m); return { p, g: Math.max(m.x, m.y, m.z), k: Math.min(m.x, m.y, m.z) }; }).filter((x) => x.g > .05 && x.g < .3 && x.k > .008).sort(() => r() - .5).slice(0, n);
    for (const { p } of K) { const o = p.kids, P = new T.Group(), k = new T.Mesh(o.geometry.clone(), o.material); o.matrixWorld.decompose(c, q, sc); k.scale.copy(sc); k.castShadow = k.receiveShadow = true; o.geometry.computeBoundingBox(); const bb = o.geometry.boundingBox, mid = bb.getCenter(new V()).multiply(sc), h = bb.getSize(new V()).multiply(sc).multiplyScalar(.5); k.position.copy(mid).negate(); P.add(k); this.scene.add(P); const at = mid.applyQuaternion(q).add(c), los = this.N.kist(P, [h.x, h.y, h.z].map((z) => Math.max(.012, Math.abs(z))), .15 + h.x * h.y * h.z * 40, [at.x, Math.max(.05, at.y), at.z], q); los.b.velocity.set((r() - .5) * v * 1.6, .8 + r() * v, (r() - .25) * v); los.b.angularVelocity.set(r() * 12 - 6, r() * 12 - 6, r() * 12 - 6); this.brok.push({ P, k, los, tot: leef ? this.nu + leef + r() * 2 : Infinity, w: 1 }); }
    while (this.brok.filter((x) => x.tot === Infinity).length > 9) this.brok.find((x) => x.tot === Infinity).tot = this.nu;
  }
  nu = 0;
  frame(t, dt) {
    this.nu = t; this.teken++; this.L.forEach((e, i) => { if (e.kom < 1) { e.kom = Math.min(1, e.kom + dt / .8); const u = e.kom, k = 1 - Math.exp(-6 * u) * Math.cos(u * 14); e.P.children[0].scale.setScalar(e.s * Math.max(.01, k)); } if ((e.kind || (this.teken + i) % 2 === 0)) e.L.leef(t + i * 3, e.praat || 0, 0, 0); if (e.vast && e.plek === 'plafond') e.P.rotation.z = Math.sin(t * 1.1 + i) * .05; });
    for (let i = this.brok.length - 1; i >= 0; i--) { const x = this.brok[i]; if (t < x.tot) continue; x.w -= dt * 2.5; if (x.w <= 0) { this.N.haalWeg(x.los); x.P.removeFromParent(); x.k.geometry.dispose(); this.brok.splice(i, 1); } else x.P.children[0].scale.multiplyScalar(Math.max(.6, 1 - dt * 5)); }
  }
  leeg(wild = false) { while (this.L.length) { const e = this.L[0]; if (wild) this.breek(e.L, 4, 2, 2); this.weg(e); } for (const x of this.brok) x.tot = Math.min(x.tot, this.nu + 1); this.bewaar(); }
  foto() { return this.L.filter((d) => !d.kind).map(({ naam, plek, code, tijd, bij, i }) => ({ naam, plek, code, tijd, bij, i })); }
  /** the room exactly as it was then */
  herstel(A) { for (const e of [...this.L]) if (!A.some((d) => d.naam === e.naam && d.code === e.code)) this.weg(e); for (const d of A) if (!this.L.some((e) => e.naam === d.naam)) { try { this.zet(d); } catch (e) { /* lost in time */ } } }
  /** for the minds: what stands here */
  tekst() { const W = { vloer: 'op de vloer', bureau: 'op het bureau', muur: 'aan de muur', plafond: 'aan het plafond' }; return this.L.length ? `\nIN DE KAMER STAAT NOG, overgebleven van eerder: ${this.L.map((e) => `"${e.naam}" (${W[e.plek]}${e.bij ? `, van toen hij ${e.bij} was` : ''}${e.los && e.los.b.quaternion.vmult({ x: 0, y: 1, z: 0 }).y < .6 ? ', omgevallen' : ''})`).join(', ')}.${this.L.length > 5 ? ` Het wordt vol. Het oudste is "${this.L[0].naam}": daar moet nu iets mee gebeuren, dus sloop het, slok het op of laat het in iets anders veranderen.` : ''}` : ''; }
  /** in the room of the trailer nothing may be kept */
  tijdelijk = false;
  bewaar() { if (this.tijdelijk) return; try { localStorage.setItem(NAAM, JSON.stringify(this.L.filter((d) => !d.kind).map(({ naam, plek, code, tijd, bij }) => ({ naam, plek, code, tijd, bij })))); } catch (e) { /* then only tonight */ } }
  terug() { let A = []; try { A = JSON.parse(localStorage.getItem(NAAM) || '[]'); } catch (e) { /* an empty room */ } this.tijdelijk = true; for (const d of Array.isArray(A) ? A.slice(0, MAX) : []) { try { if (d && typeof d.code === 'string') this.zet(d, true); } catch (e) { console.log('ding', e.message); } } this.tijdelijk = false; }
}
