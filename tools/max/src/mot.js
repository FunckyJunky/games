// mot.js: a moth that lost its way. It circles whatever gives light, and has no idea what it does to DOOS.
import * as T from 'three';
export class Mot {
  constructor(scene) {
    const g = this.g = new T.Group(), M = (c) => new T.MeshStandardMaterial({ color: c, roughness: .9, side: T.DoubleSide }), vleugel = (s) => { const q = new T.BufferGeometry(); q.setAttribute('position', new T.Float32BufferAttribute([0, 0, .025, s * .1, 0, .065, s * .115, 0, -.01, 0, 0, .02, s * .115, 0, -.01, s * .07, 0, -.075, 0, 0, .02, s * .07, 0, -.075, 0, 0, -.045], 3)); q.computeVertexNormals(); return new T.Mesh(q, M(s < 0 ? '#ffe7b8' : '#f6d59a')); };
    const lijf = new T.Mesh(new T.CapsuleGeometry(.013, .06, 4, 8), M('#b98a5e')); lijf.rotation.x = Math.PI / 2; this.v = [vleugel(-1), vleugel(1)]; g.add(lijf, ...this.v); for (const s of [-1, 1]) { const a = new T.Mesh(new T.CylinderGeometry(.002, .002, .05, 4), M('#6b3a2a')); a.position.set(s * .012, .015, .055); a.rotation.set(1, 0, -s * .5); g.add(a); }
    g.scale.setScalar(1.35); g.visible = false; g.traverse((o) => { o.castShadow = true; o.frustumCulled = false; }); scene.add(g); this.doel = new T.Vector3(); this.p = new T.Vector3(3, 2.6, .6); this.o = new T.Vector3(); this.uit = false;
  }
  kom() { this.g.visible = true; this.uit = false; this.p.set(2.6, 2.5, .7); }
  weg() { this.uit = true; }
  /** licht: the place it is drawn to, r: how wide it circles */
  frame(t, dt, licht, r) {
    if (!this.g.visible) return; const h = t * 2.6; if (this.uit) this.doel.set(3.2, 2.9, 1); else this.doel.set(licht.x + Math.cos(h) * r + Math.sin(t * 7.1) * .05, licht.y + Math.sin(t * 3.3) * .16 + Math.sin(t * 9.7) * .035, licht.z + Math.sin(h) * r * .55 + .12);
    this.o.copy(this.p); this.p.lerp(this.doel, 1 - Math.exp(-dt * (this.uit ? 1.3 : 3.2))); this.g.position.copy(this.p); this.o.subVectors(this.p, this.o); if (this.o.lengthSq() > 1e-7) this.g.rotation.set(-.35, Math.atan2(this.o.x, this.o.z), Math.sin(t * 5) * .25); const k = Math.sin(t * 46) * .95; this.v[0].rotation.z = -k; this.v[1].rotation.z = k; if (this.uit && this.p.x > 2.9) this.g.visible = false;
  }
}
