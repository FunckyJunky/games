// gi.js: light that comes off walls, floor and rugs. A grid of points through the room knows, for every lamp apart, how much light arrives there and from where, after two bounces.
// That was worked out once on a computer (tools/glovia/cabin-bake.cjs -> gi.bin), so a phone only adds the lamps up (add) and reads three small pictures. Outside the room the plain sky light stays.
// After the idea of bounce-light.js in the cinematic-3d skill, with one layer for every lamp, because here the sun, the fire and the lamps all change.
import * as T from 'three';
export const N = [14, 8, 14], MIN = [-3.24, 0, -3.24], SIZE = [6.5, 3.1, 6.5], LAMPS = ['sky', 'sun', 'fire', 'str', 'lamp'], TOT = N[0] * N[1] * N[2];
export function createGI(scene) {
  const vol = [0, 1, 2].map(() => Object.assign(new T.Data3DTexture(new Uint16Array(TOT * 4), ...N), { type: T.HalfFloatType, format: T.RGBAFormat, minFilter: T.LinearFilter, magFilter: T.LinearFilter, needsUpdate: true })), U = { gR: { value: vol[0] }, gG: { value: vol[1] }, gB: { value: vol[2] }, gOn: { value: 0 } }, seen = new Set(); let L = null, was = null;
  const G = {
    U, vol, get data() { return L; }, set(a) { L = a; was = null; U.gOn.value = 1; },
    async load(u) { const r = await fetch(u); if (!r.ok) throw new Error('no light'); const h = new Uint16Array(await r.arrayBuffer()); if (h.length != TOT * 12 * LAMPS.length) throw new Error('other light'); const f = new Float32Array(h.length); for (let i = 0; i < f.length; i++) f[i] = T.DataUtils.fromHalfFloat(h[i]); G.set(f); },
    /** w: {lamp: [r, g, b]}. Does nothing when hardly anything changed */
    add(w) { if (!L) return; const W = LAMPS.map(k => w[k] || [0, 0, 0]), f = W.flat(); if (was && f.every((v, i) => Math.abs(v - was[i]) < .006 + .012 * Math.abs(was[i]))) return; was = f; for (let c = 0; c < 3; c++) { const o = vol[c].image.data, k = W.map(q => q[c]); for (let i = 0; i < TOT * 4; i++) { let s = 0; for (let l = 0; l < k.length; l++) if (k[l]) s += L[(l * 3 + c) * TOT * 4 + i] * k[l]; o[i] = T.DataUtils.toHalfFloat(s); } vol[c].needsUpdate = true; } },
    /** teach every material in the scene to read it */
    teach() { scene.traverse(o => { if (o.isMesh) for (const m of [o.material].flat()) if (m.isMeshStandardMaterial && !seen.has(m)) { seen.add(m); const b = m.onBeforeCompile, key = m.customProgramCacheKey.bind(m), k0 = key(); m.onBeforeCompile = function (q, r) { b.call(this, q, r); Object.assign(q.uniforms, U);
      q.vertexShader = q.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 gAt;').replace('#include <project_vertex>', '#include <project_vertex>\n{vec4 a_=vec4(transformed,1.);\n#ifdef USE_INSTANCING\na_=instanceMatrix*a_;\n#endif\ngAt=(modelMatrix*a_).xyz;}');
      q.fragmentShader = q.fragmentShader.replace('#include <common>', '#include <common>\nuniform highp sampler3D gR,gG,gB;uniform float gOn;varying vec3 gAt;').replace('#include <lights_fragment_maps>', `#include <lights_fragment_maps>
      {vec3 n_=inverseTransformDirection(geometryNormal,viewMatrix),a_=(gAt+n_*.2-vec3(${MIN.map(v => v.toFixed(3)).join(',')}))/vec3(${SIZE.map(v => v.toFixed(3)).join(',')});vec4 t_=vec4(1.,n_);vec3 o_=max(a_-1.,-a_)*vec3(${SIZE.map(v => v.toFixed(3)).join(',')});float in_=gOn*(1.-smoothstep(.02,.4,max(o_.x,max(o_.y,o_.z))));
      irradiance=mix(irradiance,max(vec3(0.),vec3(dot(texture(gR,a_),t_),dot(texture(gG,a_),t_),dot(texture(gB,a_),t_))),in_);}`); }; m.customProgramCacheKey = () => k0 + '|gi'; m.needsUpdate = true; } }); }
  };
  return G;
}
