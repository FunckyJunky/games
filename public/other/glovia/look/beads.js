// beads.js: Glovia's dots as small glazed beads lying on the red. app.js decides where they are (the same rings, moods and springs); this gives
// them a body, light from the upper left, and a soft shadow that slides away as a bead rises. One draw call for the beads, one for the shadows.
import * as T from 'three';
import { roomLight, pickQuality } from './light-rig.js';

export function createBeads(canvas, n) {
  const low = pickQuality() === 'low', gl = new T.WebGLRenderer({ canvas, alpha: true, antialias: true, powerPreference: 'low-power' }); gl.toneMapping = T.ACESFilmicToneMapping; gl.toneMappingExposure = 1.35;
  const scene = new T.Scene(), cam = new T.OrthographicCamera(-1, 1, 1, -1, -500, 500), sun = new T.DirectionalLight(0xfff4e2, 2.5), fill = new T.DirectionalLight(0xff9a78, .8); sun.position.set(-.55, .75, .8); fill.position.set(.7, -.6, .35); scene.add(sun, fill);
  scene.environment = roomLight(new T.PMREMGenerator(gl), { walls: 0x6a1d12, panels: [{ at: [-7, 9, 9], size: [5, 5], color: 0xfff3e0, power: 9 }, { at: [9, -4, 6], size: [3, 6], color: 0xff7a52, power: 2.5 }] }); scene.environmentIntensity = .75;
  const mat = new T.MeshPhysicalMaterial({ color: 0xffffff, roughness: .34, clearcoat: .7, clearcoatRoughness: .18 }), beads = new T.InstancedMesh(new T.SphereGeometry(1, low ? 14 : 20, low ? 10 : 14), mat, n);
  const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), g = x.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, 'rgba(40,6,2,.62)'); g.addColorStop(.45, 'rgba(40,6,2,.34)'); g.addColorStop(1, 'rgba(40,6,2,0)'); x.fillStyle = g; x.fillRect(0, 0, 64, 64); const st = new T.CanvasTexture(c); st.colorSpace = T.SRGBColorSpace;
  const shade = new T.InstancedMesh(new T.PlaneGeometry(2, 2), new T.MeshBasicMaterial({ map: st, transparent: true, depthWrite: false, toneMapped: false }), n); shade.renderOrder = -1; for (const o of [beads, shade]) { o.frustumCulled = false; o.instanceMatrix.setUsage(T.DynamicDrawUsage); scene.add(o); }
  const m = new T.Matrix4();
  return {
    size(w, h) { gl.setPixelRatio(Math.min(2, devicePixelRatio || 1)); gl.setSize(w, h, false); cam.left = -w / 2; cam.right = w / 2; cam.top = h / 2; cam.bottom = -h / 2; cam.updateProjectionMatrix(); },
    /** P: dots with x, y (px from the middle, y down) and q (radius); st: the widest a dot gets; rgb: their colour */
    draw(P, st, rgb) {
      mat.color.setRGB(rgb[0] / 255, rgb[1] / 255, rgb[2] / 255, T.SRGBColorSpace);
      P.forEach((p, i) => { const r = Math.max(1, Math.min(st * .5, p.q * 1.42)), up = r * .4 + Math.max(0, p.q - st * .2) * 2.2; m.makeScale(r, r, r).setPosition(p.x, -p.y, up); beads.setMatrixAt(i, m); const s = r * 1.55 + up * .28; m.makeScale(s, s, 1).setPosition(p.x + up * .62 + r * .18, -p.y - up * .8 - r * .22, -40); shade.setMatrixAt(i, m); });
      beads.instanceMatrix.needsUpdate = shade.instanceMatrix.needsUpdate = true; gl.render(scene, cam);
    }
  };
}
