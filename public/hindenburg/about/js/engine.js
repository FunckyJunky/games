// A sixteen-cylinder engine out of small parts, loose or melted together. Needs three.js, so it is loaded only when somebody scrolls near it.
import * as THREE from 'three';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';
export function makeEngine(canvas) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true }), scene = new THREE.Scene(), cam = new THREE.PerspectiveCamera(32, 1, .1, 60);
  renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.toneMappingExposure = 1.15;
  scene.add(new THREE.HemisphereLight('#f4ead2', '#33424f', 2.6)); const sun = new THREE.DirectionalLight('#fff1d8', 3.6); sun.position.set(3, 6, 5); const rim = new THREE.DirectionalLight('#e2705a', 1.4); rim.position.set(-5, 1, -4); scene.add(sun, rim);
  const S = (color, roughness, metalness) => new THREE.MeshStandardMaterial({ color, roughness, metalness }), M = { cast: S('#a8adad', .55, .25), steel: S('#dfe2e0', .3, .35), dark: S('#37424c', .5, .2), brass: S('#d6a748', .35, .3), red: S('#a3171b', .5, .05), wood: S('#7a4524', .4, .05) };
  const box = new THREE.BoxGeometry(1, 1, 1), cyl = n => new THREE.CylinderGeometry(1, 1, 1, n), c6 = cyl(6), c12 = cyl(12), c28 = cyl(28), dome = new THREE.SphereGeometry(1, 7, 4, 0, 6.3, 0, 1.6), UP = new THREE.Vector3(0, 1, 0), V = (x, y, z) => new THREE.Vector3(x, y, z);
  const parts = [], base = new THREE.Matrix4(), add = (mat, geo, p, q, s) => parts.push({ mat, geo, m: base.clone().multiply(new THREE.Matrix4().compose(p, q, s)) }), Q = d => new THREE.Quaternion().setFromUnitVectors(UP, d.clone().normalize()), I = new THREE.Quaternion();
  const B = (mat, x, y, z, a, b, c) => add(mat, box, V(x, y, z), I, V(a, b, c)), rod = (mat, a, b, r, g = c12) => { const d = b.clone().sub(a); add(mat, g, a.clone().add(b).multiplyScalar(.5), Q(d), V(r, d.length(), r)); }, riv = (mat, p, n, r) => add(mat, dome, p, Q(n), V(r, r * .8, r)), bolt = (p, n, r) => { rod('steel', p, p.clone().addScaledVector(n, r * 1.3), r, c6); };
  const pipe = (mat, pts, r) => { for (let i = 0; i < pts.length - 1; i++) rod(mat, pts[i], pts[i + 1], r); };
  // crankcase, sump and side plates with their rivets
  B('cast', 0, 0, 0, 3.5, .62, .86); B('cast', 0, -.42, 0, 3.3, .3, .62); B('dark', 0, -.34, 0, 3.6, .07, 1.0);
  for (const s of [-1, 1]) { for (let i = 0; i < 8; i++) { const x = -1.53 + i * .437; B('dark', x, -.02, s * .435, .34, .4, .03); for (let k = 0; k < 5; k++) for (const y of [-.2, .16]) riv('steel', V(x - .14 + k * .07, y, s * .45), V(0, 0, s), .013); for (const u of [-.15, .15]) for (let k = 1; k < 5; k++) riv('steel', V(x + u, -.2 + k * .072, s * .45), V(0, 0, s), .013); } for (let i = 0; i < 46; i++) bolt(V(-1.74 + i * .0773, -.31, s * .47), UP, .015); }
  // two rows of eight cylinders
  for (const s of [-1, 1]) { base.makeRotationX(s * .44); for (let i = 0; i < 8; i++) { const x = -1.53 + i * .437; rod('steel', V(x, .3, 0), V(x, .82, 0), .165, c28); for (let k = 0; k < 5; k++) rod('cast', V(x, .4 + k * .075, 0), V(x, .425 + k * .075, 0), .188, c28); B('cast', x, .92, 0, .4, .22, .42); B('dark', x, 1.055, 0, .3, .07, .3);
      for (const a of [-.17, .17]) for (let k = 0; k < 4; k++) bolt(V(x - .165 + k * .11, 1.03, a), UP, .017); for (const a of [-.11, .11]) for (const c of [-.09, .09]) { rod('steel', V(x + c, 1.09, a), V(x + c, 1.15, a), .02); rod('brass', V(x + c, 1.15, a), V(x + c, 1.17, a), .028, c6); }
      rod('brass', V(x, 1.08, 0), V(x, 1.21, 0), .024, c6); pipe('brass', [V(x, 1.2, 0), V(x, 1.26, -s * .06), V(x, 1.18, -s * .28), V(x, .7, -s * .32)], .009);
      pipe('dark', [V(x, .93, s * .2), V(x, .95, s * .34), V(x + .06, .86, s * .42)], .062); for (let k = 0; k < 6; k++) { const a = k * 1.047; bolt(V(x + Math.cos(a) * .085, .93 + Math.sin(a) * .085, s * .215), V(0, 0, s), .012); } }
    rod('dark', V(-1.75, .84, s * .44), V(1.72, .84, s * .44), .085, c28); for (let i = 0; i < 9; i++) rod('cast', V(-1.72 + i * .437, .84, s * .44), V(-1.68 + i * .437, .84, s * .44), .1, c28); rod('steel', V(-1.7, 1.12, 0), V(1.7, 1.12, 0), .018); for (let i = 0; i < 30; i++) bolt(V(-1.68 + i * .116, .3, s * .2), UP, .015); }
  base.identity();
  // fuel pumps in the vee
  for (let i = 0; i < 16; i++) { const x = -1.6 + i * .213; rod('brass', V(x, .42, 0), V(x, .56, 0), .036, c12); rod('steel', V(x, .56, 0), V(x, .6, 0), .022, c6); } rod('cast', V(-1.75, .4, 0), V(1.7, .4, 0), .075, c12); rod('red', V(-1.7, .72, 0), V(1.7, .72, 0), .03);
  // gear case, shaft and propeller
  rod('cast', V(1.75, .02, 0), V(2.05, .02, 0), .5, c28); rod('cast', V(2.05, .02, 0), V(2.4, .02, 0), .3, c28); for (let k = 0; k < 28; k++) { const a = k * .2244; bolt(V(2.05, .02 + Math.cos(a) * .44, Math.sin(a) * .44), V(1, 0, 0), .02); } for (let k = 0; k < 16; k++) { const a = k * .3927; bolt(V(2.4, .02 + Math.cos(a) * .24, Math.sin(a) * .24), V(1, 0, 0), .016); }
  rod('steel', V(2.4, .02, 0), V(2.75, .02, 0), .11, c28); rod('steel', V(2.68, .02, 0), V(2.86, .02, 0), .2, c28); for (let k = 0; k < 4; k++) { base.makeTranslation(2.77, .02, 0).multiply(new THREE.Matrix4().makeRotationX(k * Math.PI / 2 + .5)); for (let i = 0; i < 9; i++) { const t = i / 8, q = new THREE.Quaternion().setFromAxisAngle(UP, .95 - t * .6); add('wood', box, V(0, .22 + i * .115, 0), q, V(.075 - t * .045, .117, .2 + Math.sin(t * 2.6 + .35) * .13)); } for (let i = 0; i < 7; i++) riv('brass', V(.03, .9 + i * .035, .1), V(1, 0, 0), .01); } base.identity();
  for (let k = 0; k < 8; k++) { const a = k * .785; bolt(V(2.86, .02 + Math.cos(a) * .15, Math.sin(a) * .15), V(1, 0, 0), .02); }
  // starting wheel at the back, small dials
  rod('cast', V(-1.75, 0, 0), V(-1.98, 0, 0), .36, c28); for (let k = 0; k < 20; k++) { const a = k * .314; bolt(V(-1.98, Math.cos(a) * .31, Math.sin(a) * .31), V(-1, 0, 0), .018); } for (let i = 0; i < 3; i++) { rod('brass', V(-1.99, .5, -.22 + i * .22), V(-1.92, .5, -.22 + i * .22), .09, c28); rod('dark', V(-1.96, .3, -.22 + i * .22), V(-1.96, .45, -.22 + i * .22), .012); }

  const loose = new THREE.Group(), melted = new THREE.Group(), all = new THREE.Group(); all.add(loose, melted); scene.add(all); all.position.x = -.4;
  const items = parts.map((p, i) => { const o = new THREE.Mesh(p.geo, M[p.mat]); o.applyMatrix4(p.m); o.updateMatrix(); o.matrixAutoUpdate = o.frustumCulled = false; loose.add(o); const h = o.position.clone(), r = Math.sin(i * 12.9898) * 43758.5453, j = r - Math.floor(r); return { o, h, d: V(h.x * .32, h.y * .75 + .05, h.z * 1.15).multiplyScalar(.55 + j * .75) }; });
  const by = {}; for (const p of parts) { const g = p.geo.clone().applyMatrix4(p.m); (by[p.mat] ||= []).push(g); } for (const k in by) { const m = new THREE.Mesh(mergeGeometries(by[k]), M[k]); melted.add(m); }
  let e = -1; const spread = v => { if (v === e) return; e = v; for (const q of items) { q.o.position.copy(q.h).addScaledVector(q.d, v); q.o.updateMatrix(); q.o.matrixWorldNeedsUpdate = true; } };
  let yaw = .8, pitch = .32, w = 0, h = 0;
  return { count: parts.length, kinds: Object.keys(by).length, turn: (a, b) => { yaw += a; pitch = Math.max(-.2, Math.min(1.1, pitch + b)); }, size: (W, H, d) => { w = W; h = H; renderer.setPixelRatio(d); renderer.setSize(W, H, false); cam.aspect = W / H; cam.updateProjectionMatrix(); },
    draw: (melt, open) => { loose.visible = !melt; melted.visible = melt; if (!melt) spread(open); const d = cam.aspect < 1.3 ? 12.6 / Math.max(.75, cam.aspect) : 9.2; cam.position.set(Math.sin(yaw) * Math.cos(pitch) * d, Math.sin(pitch) * d + .2, Math.cos(yaw) * Math.cos(pitch) * d); cam.lookAt(0, cam.aspect < 1.3 ? .75 : .5, 0); const t = performance.now(); renderer.render(scene, cam); return [renderer.info.render.calls, performance.now() - t]; } };
}
