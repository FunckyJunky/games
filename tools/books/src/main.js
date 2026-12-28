// ==== error.blue/books: a bookcase; every book game is a book in it (shelf.js). Built with the realism-12 steps:
// 1 noise 2 normals 3 roughness (wood, cloth) 4 occlusion 5 soft shadows (window, lamp) 6 wax candle 7 polished floor 9 rim light 10 beam of moonlight 11 bloom 12 ACES. (8, caustics, needs water: not here)
import * as T from 'three';
import { GTAOPass } from 'three/addons/postprocessing/GTAOPass.js';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';
import { surface, metresUV } from './kit/surface-maps.js';
import { softShadow, roomLight, lightShaft, dropIfSlow } from './kit/light-rig.js';
import { lightTricks, waxMaterial, windowShadow } from './kit/realism.js';
import { createFinish, reflectiveFloor } from './kit/webgl-finish.js';
import { BOOKS } from './shelf.js';

const $ = (i) => document.getElementById(i), V = (x, y, z) => new T.Vector3(x, y, z), clamp = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, mix = (a, b, t) => a + (b - a) * t, ease = (t) => { t = clamp(t); return t * t * (3 - 2 * t); };
let seed = 7; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
const still = matchMedia('(prefers-reduced-motion: reduce)').matches, touch = matchMedia('(pointer:coarse)').matches;
const BAY = .66, ROW = .325, ROWS = 4, Y0 = .115, D = .25, SIDE = .028, TOP = Y0 + ROWS * ROW;

async function start() {
  await Promise.all([['Fell', 'fell'], ['Rock', 'rock'], ['Silk', 'silk']].map(([n, f]) => new FontFace(n, `url(${f}.woff2)`).load().then((x) => document.fonts.add(x)).catch(() => {})));
  const renderer = new T.WebGLRenderer({ canvas: $('c'), antialias: false, powerPreference: 'high-performance' });
  let dpr = Math.min(devicePixelRatio, touch ? 1.75 : 1.75), quality = new URLSearchParams(location.search).get('quality') || 'high';
  renderer.setPixelRatio(dpr); renderer.setSize(innerWidth, innerHeight, false); renderer.shadowMap.enabled = true; renderer.shadowMap.type = T.PCFSoftShadowMap;
  const scene = new T.Scene(); scene.background = new T.Color(0x040405); scene.fog = new T.FogExp2(0x040405, .12);
  const camera = new T.PerspectiveCamera(36, 1, .02, 30);

  // ---- wood
  const oak = surface('wood', { color: 0x5a3a24, wear: .45, seed: 4, size: 1024, relief: 1.5 }), oakM = new T.MeshStandardMaterial({ ...oak.props, roughness: .95 });
  const back = surface('wood', { color: 0x33211a, wear: .3, planks: 5, seed: 9, size: 512, relief: 1.4 }), backM = new T.MeshStandardMaterial(back.props);
  const wood = (w, h, d, x, y, z, turn) => { const g = new RoundedBoxGeometry(w, h, d, 2, .0035); metresUV(g, .9); if (turn) { const u = g.attributes.uv; for (let i = 0; i < u.count; i++) u.setXY(i, u.getY(i) + x * 3.7, u.getX(i) + y); } else { const u = g.attributes.uv; for (let i = 0; i < u.count; i++) u.setXY(i, u.getX(i) + y * 2.3 + x, u.getY(i) + y * 5.1); } const m = new T.Mesh(g, oakM); m.position.set(x, y, z); m.castShadow = m.receiveShadow = true; scene.add(m); return m; };
  const full = BAY * 3 + SIDE * 4, step = BAY + SIDE;
  for (let i = 0; i <= 3; i++) wood(SIDE, TOP + .02, D + .02, -full / 2 + SIDE / 2 + i * step, (TOP + .02) / 2, D / 2, true);
  for (let r = 0; r <= ROWS; r++) for (let b = -1; b <= 1; b++) wood(BAY, .022, D, b * step, Y0 + r * ROW - .011, D / 2);
  wood(full + .05, .05, D + .05, 0, TOP + .045, D / 2 + .012); wood(full + .09, .022, D + .08, 0, TOP + .08, D / 2 + .02); wood(full + .03, Y0 - .03, .02, 0, (Y0 - .03) / 2, D + .005); wood(full + .05, .02, D + .045, 0, .01, D / 2 + .015);
  { const m = new T.Mesh(new T.PlaneGeometry(full, TOP), backM); m.position.set(0, TOP / 2, .004); m.receiveShadow = true; back.repeat(3, 2); scene.add(m); }
  { const s = surface('plaster', { color: 0x2c2f35, wear: .5, seed: 3 }), m = new T.Mesh(new T.PlaneGeometry(9, 5), new T.MeshStandardMaterial(s.props)); s.repeat(6, 3); m.position.set(0, 2.5, -.01); m.receiveShadow = true; scene.add(m); }
  const boards = surface('wood', { color: 0x3a2619, wear: .5, planks: 6, seed: 21, size: 1024 }), fm = new T.MeshStandardMaterial({ ...boards.props, roughness: .5 }); boards.repeat(5, 5);
  const floor = new T.Mesh(new T.PlaneGeometry(7, 7), fm); floor.rotation.x = -Math.PI / 2; floor.position.set(0, 0, 3.2); floor.receiveShadow = true; scene.add(floor);

  // ---- a plate with one word on the cornice
  { const c = document.createElement('canvas'); c.width = 512; c.height = 128; const k = c.getContext('2d'); k.fillStyle = '#a8803c'; k.fillRect(0, 0, 512, 128); k.strokeStyle = '#3a2609'; k.lineWidth = 5; k.strokeRect(14, 14, 484, 100); k.fillStyle = '#2a1b06'; k.font = '76px Fell'; k.textAlign = 'center'; k.textBaseline = 'middle'; k.fillText('B O O K S', 256, 68);
    const t = new T.CanvasTexture(c); t.colorSpace = T.SRGBColorSpace; t.anisotropy = 8; const m = new T.Mesh(new RoundedBoxGeometry(.15, .034, .004, 2, .0015), new T.MeshStandardMaterial({ color: 0xa8803c, metalness: .9, roughness: .38 })); m.position.set(0, TOP + .045, D + .04); const p = new T.Mesh(new T.PlaneGeometry(.146, .031), new T.MeshStandardMaterial({ map: t, metalness: .85, roughness: .36 })); p.position.z = .0022; m.add(p); scene.add(m); }

  // ---- where the books go
  const slots = [], order = [2, 1, 3, 0], per = 2;
  BOOKS.forEach((b, i) => { const bay = [0, 1, -1][Math.floor(i / 8) % 3], j = i % 8, r = order[Math.floor(j / per)], k = j % per; slots.push({ b, bay, r, x: (k ? .125 : -.135) + (r % 2 ? .03 : -.03) + (BOOKS.length % per && i === BOOKS.length - 1 ? .1 : 0) }); });
  const candleAt = { bay: 0, r: 3, x: -.2 };
  const fill = [];
  for (let bay = -1; bay <= 1; bay++) for (let r = 0; r < ROWS; r++) {
    const y = Y0 + r * ROW, cx = bay * step, holes = slots.filter((s) => s.bay === bay && s.r === r).map((s) => [s.x - s.b.size[0] / 2 - .004, s.x + s.b.size[0] / 2 + .004]);
    if (candleAt.bay === bay && candleAt.r === r) holes.push([candleAt.x - .06, candleAt.x + .06]);
    let x = -BAY / 2 + .004; const gapAt = rnd() < .6 ? mix(-.2, .28, rnd()) : 9; let gapped = false;
    while (x < BAY / 2 - .012) {
      const t = .016 + rnd() * rnd() * .04, h = .185 + rnd() * .1, H = holes.find((q) => x + t > q[0] && x < q[1]);
      if (H) { x = H[1]; continue; }
      if (!gapped && x > gapAt && !holes.some((q) => x + .12 > q[0] && x < q[1])) { gapped = true; if (x + .1 > BAY / 2) break; const a = .2 + rnd() * .12; fill.push({ x: cx + x + t * .5 + h * Math.sin(a) * .5, y: y + h * .5 * Math.cos(a) + t * .5 * Math.sin(a), z: D - .02 - rnd() * .02, t, h, d: .16 + rnd() * .03, a }); x += h * Math.sin(a) + t * 1.1 + .008; continue; }
      if (x + t > BAY / 2) break;
      fill.push({ x: cx + x + t / 2, y: y + h / 2, z: D - .022 - rnd() * .024, t: t - .0012, h, d: .155 + rnd() * .04, a: 0 }); x += t;
    }
  }
  // old books nobody opens: a binding with raised bands, and paper in it
  const cloth = surface('fabric', { color: 0xffffff, wrinkle: .25, threads: 90, seed: 5 }), bindM = new T.MeshStandardMaterial({ ...cloth.props, roughness: .9 }), pageS = surface('wood', { color: 0xc9b78e, wear: 0, seed: 12, size: 256 }), pageM = new T.MeshStandardMaterial({ ...pageS.props, metalness: 0 });
  const merge = (list) => { const P = [], N = [], U = []; for (const [w, h, d, x, y, z] of list) { const g = new T.BoxGeometry(w, h, d).toNonIndexed(); g.translate(x, y, z); P.push(...g.attributes.position.array); N.push(...g.attributes.normal.array); U.push(...g.attributes.uv.array.map((v) => v * 1.7)); } const g = new T.BufferGeometry(); g.setAttribute('position', new T.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new T.Float32BufferAttribute(N, 3)); g.setAttribute('uv', new T.Float32BufferAttribute(U, 2)); return g; };
  const bind = merge([[.1, 1, 1, -.45, 0, -.5], [.1, 1, 1, .45, 0, -.5], [1, 1, .03, 0, 0, -.015], ...[.36, .2, -.2, -.36].map((y) => [1.02, .016, .03, 0, y, .004])]), leaf = merge([[.82, .965, .95, 0, 0, -.5]]);
  const A = new T.InstancedMesh(bind, bindM, fill.length), B = new T.InstancedMesh(leaf, pageM, fill.length), m4 = new T.Matrix4(), q4 = new T.Quaternion(), tones = [0x3a2a20, 0x4a1f1a, 0x26332c, 0x2a2f3d, 0x54422c, 0x1f1c1c, 0x3f3a35, 0x5a3322, 0x2d2433, 0x6a5a40];
  fill.forEach((f, i) => { f.i = i; f.wob = 0; f.v = 0; f.col = new T.Color(tones[Math.floor(rnd() * tones.length)]).multiplyScalar(.8 + rnd() * .5); A.setColorAt(i, f.col); });
  const seat = (f, dz = 0) => { q4.setFromEuler(new T.Euler(f.wob * .5, 0, -f.a)); m4.compose(V(f.x, f.y, f.z + dz), q4, V(f.t, f.h, f.d)); A.setMatrixAt(f.i, m4); B.setMatrixAt(f.i, m4); };
  fill.forEach((f) => seat(f)); for (const m of [A, B]) { m.castShadow = m.receiveShadow = true; scene.add(m); }

  // ---- the book games
  const linen = surface('fabric', { color: 0xffffff, wrinkle: .1, threads: 120, seed: 8 }), books = [];
  const tex = (w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const t = new T.CanvasTexture(c); t.colorSpace = T.SRGBColorSpace; t.anisotropy = 8; return { c, k: c.getContext('2d'), t, w, h }; };
  const nrm = linen.normalMap;
  for (const s of slots) {
    const b = s.b, [t, h] = b.size, d = .178, G = new T.Group(), col = new T.Color(b.cloth), M = new T.MeshStandardMaterial({ color: col, normalMap: nrm, roughness: .96, envMapIntensity: .4 }), th = .0036;
    const cov = tex(512, Math.round(512 * h / d)), spi = tex(Math.round(520 * t / h * 1.4), 728), art = new T.MeshStandardMaterial({ map: cov.t, normalMap: nrm, normalScale: new T.Vector2(.5, .5), roughness: .62, emissiveMap: cov.t, emissive: 0xffffff, emissiveIntensity: .16 }), spM = new T.MeshStandardMaterial({ map: spi.t, normalMap: nrm, normalScale: new T.Vector2(.5, .5), roughness: 1, envMapIntensity: .3, emissiveMap: spi.t, emissive: 0xffffff, emissiveIntensity: .2 });
    const box = (w, hh, dd, m) => { const g = new RoundedBoxGeometry(w, hh, dd, 2, Math.min(w, dd) * .35), q = new T.Mesh(g, m); q.castShadow = q.receiveShadow = true; return q; };
    const rear = box(d, h, th, M); rear.position.set(d / 2, 0, -t / 2 + th / 2); const spine = box(th, h, t, M); spine.position.set(-th * .3, 0, 0);
    const sp = new T.Mesh(new T.PlaneGeometry(t * .985, h * .992), spM); sp.rotation.y = -Math.PI / 2; sp.position.set(-th * .8 - .0003, 0, 0);
    const pages = new T.Mesh(new T.BoxGeometry(d - .009, h - .01, t - th * 2.2), pageM); pages.position.set((d - .009) / 2 + .001, 0, 0); pages.castShadow = pages.receiveShadow = true;
    const hinge = new T.Group(); hinge.position.set(0, 0, t / 2 - th / 2); const front = box(d, h, th, M); front.position.x = d / 2; const face = new T.Mesh(new T.PlaneGeometry(d * .985, h * .99), art); face.position.set(d / 2, 0, th / 2 + .0003); hinge.add(front, face);
    const lit = new T.Mesh(new T.PlaneGeometry(d - .02, h - .02), new T.MeshBasicMaterial({ color: new T.Color(b.glow), transparent: true, opacity: 0, toneMapped: true })); lit.position.set(d / 2, 0, t / 2 - th * .9); lit.userData.effect = true;
    G.add(rear, spine, sp, pages, hinge, lit); const home = V(s.bay * step + s.x, Y0 + s.r * ROW + h / 2, D + .004); G.position.copy(home); G.rotation.y = Math.PI / 2; scene.add(G);
    const e = { b, G, cloth: M, hinge, lit, art, spM, cov, spi, home, t, h, d, out: 0, outV: 0, pick: 0, open: 0, off: rnd() * 9, last: 0 }; for (const m of [rear, spine, sp, pages, front, face]) m.userData.book = e; books.push(e);
  }
  function drawSpine(e, t) { const { k, w, h } = e.spi, b = e.b; k.fillStyle = '#' + new T.Color(b.cloth).getHexString(); k.fillRect(0, 0, w, h); const g = k.createLinearGradient(0, 0, w, 0); g.addColorStop(0, 'rgba(0,0,0,.45)'); g.addColorStop(.3, 'rgba(255,255,255,.07)'); g.addColorStop(1, 'rgba(0,0,0,.5)'); k.fillStyle = g; k.fillRect(0, 0, w, h);
    k.fillStyle = b.glow; k.globalAlpha = .9; for (const y of [26, 34, h - 30, h - 38, h * .775]) k.fillRect(w * .06, y, w * .88, 3); k.globalAlpha = 1; k.fillStyle = b.ink; k.save(); k.translate(w / 2, h * .40); k.rotate(Math.PI / 2); k.textAlign = 'center'; k.textBaseline = 'middle'; const f = b.id === 'burrow' ? 'Silk' : b.id === 'candide' ? 'Rock' : 'Fell'; let z = w * .62; k.font = `${z}px ${f}`; const m = k.measureText(b.title).width; if (m > h * .64) { z *= h * .64 / m; k.font = `${z}px ${f}`; } k.fillText(b.title, 0, z * .04); k.restore(); b.mark(k, w / 2, h * .865, Math.min(w * .3, 34), t); e.spi.t.needsUpdate = true; }
  function drawCover(e, t) { const { k, w, h } = e.cov, b = e.b; k.save(); b.cover(k, w, h, t); k.strokeStyle = b.ink; k.globalAlpha = .5; k.lineWidth = 3; k.strokeRect(16, 16, w - 32, h - 32); k.globalAlpha = 1; k.restore(); e.cov.t.needsUpdate = true; }
  books.forEach((e) => { drawSpine(e, e.off); drawCover(e, 1); });

  // ---- candle
  const cx = candleAt.x, cy = Y0 + candleAt.r * ROW, flameAt = V(cx, cy + .148, D - .07), wax = waxMaterial({ flame: flameAt, size: .055, strength: 1 });
  { const g = new T.CylinderGeometry(.02, .0215, .115, 40, 10); const p = g.attributes.position; for (let i = 0; i < p.count; i++) { const a = Math.atan2(p.getZ(i), p.getX(i)), y = p.getY(i), k = 1 + .05 * Math.max(0, Math.sin(a * 5 + 1)) * clamp((y + .05) * 14); p.setX(i, p.getX(i) * k); p.setZ(i, p.getZ(i) * k); } g.computeVertexNormals(); const m = new T.Mesh(g, wax); m.position.set(cx, cy + .0685, D - .07); m.castShadow = m.receiveShadow = true; scene.add(m); const brass = new T.MeshStandardMaterial({ color: 0x8a6a34, metalness: .9, roughness: .4 }), dish = new T.Mesh(new T.CylinderGeometry(.045, .032, .01, 48), brass); dish.position.set(cx, cy + .006, D - .07); dish.castShadow = dish.receiveShadow = true; scene.add(dish); const wick = new T.Mesh(new T.CylinderGeometry(.0009, .0009, .014, 6), new T.MeshBasicMaterial({ color: 0x120a06 })); wick.position.set(cx, cy + .131, D - .07); scene.add(wick); m.userData.candle = dish.userData.candle = true; }
  const flame = new T.Mesh(new T.PlaneGeometry(.034, .062), new T.ShaderMaterial({ transparent: true, depthWrite: false, blending: T.AdditiveBlending, uniforms: { t: { value: 0 }, k: { value: 0 }, w: { value: 0 } }, vertexShader: 'varying vec2 u;void main(){u=uv;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: 'varying vec2 u;uniform float t,k,w;void main(){vec2 p=vec2((u.x-.5)*2.,u.y);p.x+=(sin(p.y*5.-t*9.)*.10+sin(t*3.1)*.06+w)*p.y*p.y;float r=.42*sqrt(max(0.,p.y+.02))*pow(max(0.,1.-p.y),.75)*1.9;float d=1.-smoothstep(r*.35,r+.02,abs(p.x));float c=d*smoothstep(0.,.08,p.y);vec3 a=mix(vec3(1.,.38,.07),vec3(1.,.86,.55),smoothstep(.2,.9,c));a=mix(vec3(.15,.25,.9),a,smoothstep(.0,.22,p.y));gl_FragColor=vec4(a*c*k*4.2,1.);}' })); flame.position.copy(flameAt).add(V(0, .012, 0)); flame.userData.effect = true; scene.add(flame);
  const fire = new T.PointLight(0xff9a48, 0, 2.6, 1.6); fire.position.copy(flameAt).add(V(0, .02, .05)); scene.add(fire); let burning = 1;

  // ---- light: the moon through a window, and a lamp in your hand
  const moon = softShadow(new T.DirectionalLight(0x9db8ff, 1.5), { softness: 4, size: 2048, area: 1.6, far: 9, still: true }); moon.position.set(-2.1, 3.0, 3.6); moon.target.position.set(.1, .78, .1); scene.add(moon, moon.target); scene.add(windowShadow(moon, { width: 1.25, height: 1.5, bars: 1, near: .6 }));
  const lamp = softShadow(new T.SpotLight(0xffc98a, 0, 6, .34, .95, 1.4), { softness: 5, size: 1024, near: .2, far: 6 }); lamp.shadow.bias = -.0006; lamp.position.set(.2, 1.1, 2.3); scene.add(lamp, lamp.target);
  const inner = new T.PointLight(0xffffff, 0, 1.4, 1.5); scene.add(inner);
  const pm = new T.PMREMGenerator(renderer); scene.environment = roomLight(pm, { walls: 0x07080a, panels: [{ at: [-4, 4, 5], size: [2.5, 3], color: 0xa9c1ff, power: 5 }, { at: [3, 1.2, 4], size: [2, 1.2], color: 0xffb060, power: 2.4 }] }); scene.environmentIntensity = .5;
  const shaft = lightShaft({ from: [-1.5, 2.45, 2.6], to: [.15, .2, .35], top: .35, bottom: .75, color: 0xaec6ff, strength: .07, dust: 0 }); scene.add(shaft);
  lightTricks(scene, { rim: { strength: .16, color: 0x7fa2ff, from: V(-.8, .5, .3) }, skip: books.flatMap((e) => [e.art, e.spM, e.cloth]) });
  const mirror = reflectiveFloor(floor, { strength: .9, blur: 4 });
  const make = () => createFinish({ renderer, scene, camera, AOPass: GTAOPass, quality, floors: [mirror], ao: { radius: .09, strength: 1.35 }, bloom: { strength: .2, radius: .6, threshold: 1 }, grade: { toneMapping: T.ACESFilmicToneMapping, exposure: 1.3, vignette: .34, grain: .03 } });
  let finish = make(); const slow = dropIfSlow(() => { if (dpr > 1.01) { dpr = 1; renderer.setPixelRatio(1); size(); slow2 = dropIfSlow(() => { quality = 'low'; finish.dispose(); finish = make(); size(); }, { fps: 40 }); } }, { fps: 42 }); let slow2 = null;

  // ---- dust that comes off a book
  const ND = 140, dp = new Float32Array(ND * 3).fill(-9), dust = [], dg = new T.BufferGeometry(); dg.setAttribute('position', new T.BufferAttribute(dp, 3)); const dm = new T.PointsMaterial({ color: 0xffdfb0, size: .0035, transparent: true, opacity: .5, depthWrite: false, blending: T.AdditiveBlending }), dots = new T.Points(dg, dm); dots.frustumCulled = false; dots.userData.effect = true; scene.add(dots); let di = 0;
  const puff = (p, n, s = 1, col) => { if (col) dm.color.set(col); for (let i = 0; i < n; i++) { const j = di++ % ND; dust[j] = { x: p.x + (rnd() - .5) * .08, y: p.y + (rnd() - .5) * .2, z: p.z + .02, vx: (rnd() - .5) * .16 * s, vy: (rnd() - .2) * .12 * s, vz: rnd() * .2 * s, t: 0, d: 1.4 + rnd() * 2 }; } };

  // ---- sound: wood, cloth and paper, made on the spot
  let AC = null; const snd = (kind) => { try { AC ||= new (window.AudioContext || window.webkitAudioContext)(); if (AC.state !== 'running') AC.resume(); const t = AC.currentTime, n = AC.createBufferSource(), L = kind === 'thud' ? .18 : .45, b = AC.createBuffer(1, AC.sampleRate * L, AC.sampleRate), d = b.getChannelData(0); for (let i = 0; i < d.length; i++) { const q = i / d.length; d[i] = (Math.random() * 2 - 1) * (kind === 'thud' ? Math.pow(1 - q, 6) : Math.sin(q * 3.14) * (.5 + .5 * Math.sin(q * 40 + q * q * 30))); } n.buffer = b; const f = AC.createBiquadFilter(); f.type = kind === 'thud' ? 'lowpass' : 'bandpass'; f.frequency.value = kind === 'thud' ? 260 : kind === 'page' ? 3400 : 1500; f.Q.value = .7; const g = AC.createGain(); g.gain.value = kind === 'thud' ? .9 : kind === 'page' ? .16 : .12; n.connect(f); f.connect(g); g.connect(AC.destination); n.start(t); } catch (e) {} };

  // ---- picking
  let sel = null, going = 0, hover = null; const ptr = V(0, 0, 0), aim = { x: 0, y: .1, on: 0 }, ray = new T.Raycaster(), N2 = new T.Vector2(); let idle = 0;
  const hit = (x, y) => { N2.set(x / innerWidth * 2 - 1, 1 - y / innerHeight * 2); ray.setFromCamera(N2, camera); const h = ray.intersectObjects(solid, false)[0]; if (!h) return {}; let o = h.object; if (o === A || o === B) { // a near miss still finds the book game beside it
      let best = null, bd = 1e9; for (const e of books) { if (e === sel) continue; const p = e.home.clone().project(camera), dx = Math.abs((p.x + 1) / 2 * innerWidth - x), dy = Math.abs((1 - p.y) / 2 * innerHeight - y), hh = e.h * unit() / 2; if (dx < Math.max(26, e.t * unit() * .6) && dy < hh * 1.05 && dx < bd) { bd = dx; best = e; } } if (best) return { book: best }; return { old: fill[h.instanceId] }; } if (o.userData.candle) return { candle: true }; return { book: o.userData.book }; };
  const solid = [A, B]; scene.traverse((o) => { if (o.isMesh && (o.userData.book || o.userData.candle || o.material === oakM)) solid.push(o); });
  const unit = () => innerHeight / (2 * Math.tan(camera.fov * Math.PI / 360) * (camera.position.z - D));
  function take(e) { if (sel === e || going) return; if (sel) put(); sel = e; e.back = false; snd('slide'); puff(e.home, 26, 1, 0xffdfb0); $('bar').classList.add('on'); $('open').setAttribute('aria-label', 'Open ' + e.b.title); const l = document.createElement('link'); l.rel = 'prefetch'; l.href = e.b.url; if (e.b.url[0] === '/') document.head.append(l); }
  function put() { if (!sel || going) return; sel.back = true; const e = sel; sel = null; $('bar').classList.remove('on'); setTimeout(() => snd('thud'), 560); setTimeout(() => puff(e.home, 14), 600); }
  function open() { if (!sel || going) return; going = 1e-4; snd('page'); $('bar').classList.remove('on'); }
  window.openBook = (id) => { const e = books.find((x) => x.b.id === id); if (e) take(e); };
  let down = null; const cv = $('c');
  addEventListener('pointermove', (e) => { aim.x = e.clientX / innerWidth * 2 - 1; aim.y = 1 - e.clientY / innerHeight * 2; idle = 0; if (e.pointerType === 'mouse' && !going) { const h = hit(e.clientX, e.clientY); hover = h.book || null; cv.style.cursor = h.book || h.candle ? 'pointer' : ''; } else if (e.buttons) { const h = hit(e.clientX, e.clientY); hover = h.book || null; } });
  cv.addEventListener('pointerdown', (e) => { down = [e.clientX, e.clientY]; aim.x = e.clientX / innerWidth * 2 - 1; aim.y = 1 - e.clientY / innerHeight * 2; idle = 0; });
  cv.addEventListener('pointerup', (e) => { const d = down; down = null; if (!d || going) return; const dx = e.clientX - d[0], dy = e.clientY - d[1]; if (sel && Math.abs(dx) > 45 && Math.abs(dx) > Math.abs(dy)) { const i = books.indexOf(sel); take(books[(i + (dx < 0 ? 1 : books.length - 1)) % books.length]); return; } if (Math.hypot(dx, dy) > 14) { hover = null; return; } const h = hit(e.clientX, e.clientY); hover = null;
    if (sel) { if (h.book === sel) open(); else if (h.book) take(h.book); else put(); return; } if (h.book) take(h.book); else if (h.candle) { burning = burning ? 0 : 1; puff(flameAt, 10, .5, 0xcfd6e6); snd('slide'); } else if (h.old) { h.old.v += 4; puff(V(h.old.x, h.old.y + h.old.h / 2, h.old.z), 8, .7, 0xffdfb0); snd('thud'); } });
  $('open').onclick = open; addEventListener('keydown', (e) => { const i = sel ? books.indexOf(sel) : -1; if (e.key === 'ArrowRight') take(books[(i + 1) % books.length]); else if (e.key === 'ArrowLeft') take(books[(i + books.length - 1 + (i < 0 ? 1 : 0)) % books.length]); else if (e.key === 'Escape') put(); else if (e.key === 'Enter' && document.activeElement === document.body) open(); });
  addEventListener('pageshow', (e) => { if (e.persisted) location.reload(); });

  let view = { z: 3, y: .8 };
  function size() { const w = innerWidth, h = innerHeight, a = w / h; camera.aspect = a; camera.fov = 36; const k = Math.tan(18 * Math.PI / 180), wide = a > 1 ? 1.62 : .80, need = Math.max(wide / (2 * k * a), (a > 1 ? 1.12 : 1.5) / (2 * k)); view = { z: D + need, y: a > 1 ? .83 : a < .56 ? TOP / 2 + .02 : .78 }; camera.updateProjectionMatrix(); renderer.setSize(w, h, false); finish.resize(w, h); }
  addEventListener('resize', size); size();

  // ---- every picture
  const qF = new T.Quaternion(), qS = new T.Quaternion().setFromEuler(new T.Euler(0, Math.PI / 2, 0)), pF = V(0, 0, 0), look = V(0, .8, 0), sway = { x: 0, y: 0 }; let last = 0, clock = 0, gone = false; $('load').remove();
  function step_(dt) {
    clock += dt; idle += dt; const t = clock, on = ease((t - .35) / 1.6), W = still ? 0 : 1;
    const ax = idle > 6 ? Math.sin(t * .33) * .55 : aim.x, ay = idle > 6 ? .12 + Math.sin(t * .47) * .4 : aim.y; sway.x += (ax - sway.x) * Math.min(1, dt * 3); sway.y += (ay - sway.y) * Math.min(1, dt * 3);
    const g = clamp(going), inn = ease(ease(t / 2.6)); camera.position.set(sway.x * .10 * W, view.y + sway.y * .05 * W, view.z + (1 - inn) * .5 * W); look.set(sway.x * .02, view.y - .01 + sway.y * .02, .1);
    // the chosen book: in front of you, a little turned by your hand
    const dist = (camera.aspect > 1 ? .62 : Math.max(.62, .178 * 1.42 / (2 * Math.tan(camera.fov * Math.PI / 360) * camera.aspect)));
    for (const e of books) {
      const s = e === sel, tgt = s ? 1 : 0; e.pick = clamp(e.pick + (tgt ? dt / .95 : -dt / .7)); const p1 = ease(e.pick / .42), p2 = ease((e.pick - .28) / .72); const want = hover === e && !s ? 1 : 0; e.outV += ((want - e.out) * 120 - e.outV * 14) * dt; e.out += e.outV * dt;
      const arrive = ease((t - .9 - e.home.x * .6 - (TOP - e.home.y) * .35) / .55), z0 = e.home.z + e.out * .035 + (1 - arrive) * .16;
      if (e.pick > 0 || e.moving) { pF.set(camera.position.x - e.d / 2 * 1 + sway.x * .012, camera.position.y + .022 + Math.sin(t * 1.3) * .002, camera.position.z - dist); const mx = V(e.home.x, e.home.y, e.home.z + .22 * p1); e.G.position.lerpVectors(mx, pF, p2); qF.setFromEuler(new T.Euler(-sway.y * .16, sway.x * .3 + .34 + Math.sin(t * .8) * .05, 0)); if (g > 0 && s) qF.slerp(new T.Quaternion(), ease(g * 2)); e.G.quaternion.slerpQuaternions(qS, qF, p2); e.moving = e.pick > 0; moon.shadow.needsUpdate = true; }
      else { e.G.position.set(e.home.x, e.home.y, z0); e.G.rotation.set(0, Math.PI / 2, e.out * -.05); if (arrive < 1 || Math.abs(e.outV) > .01) moon.shadow.needsUpdate = true; if (arrive >= 1 && !e.in) { e.in = true; puff(e.home, 5, .6, 0xffdfb0); } }
      e.open = s ? ease(g * 1.7) : Math.max(0, e.open - dt * 3); e.hinge.rotation.y = -e.open * 2.75; const pk = ease(e.pick);
      e.lit.material.opacity = e.open; e.lit.material.color.set(e.b.glow).multiplyScalar(1 + e.open * 3 * ease(g * 1.4)); e.art.emissiveIntensity = .12 + .42 * pk; e.spM.emissiveIntensity = .2 + .25 * e.out + .05 * Math.sin(t * 1.4 + e.off);
      if (e.pick > .05 && t - e.last > 1 / 30) { e.last = t; drawCover(e, t + e.off * 0); } else if (e.pick <= .05 && t - e.last > .12) { e.last = t + rnd() * .02; drawSpine(e, t + e.off); }
    }
    // opening: into the light
    if (going) { going += dt / 2.0; const e = sel; inner.color.set(e.b.glow); inner.intensity = 1.6 * e.open; inner.position.copy(e.G.position).add(V(e.d / 2, 0, .12)); const f = ease((going - .32) / .62); camera.position.lerp(V(e.G.position.x + e.d / 2, e.G.position.y, e.G.position.z + e.t / 2 + .05), f); if (rnd() < dt * 60) puff(V(e.G.position.x + e.d / 2, e.G.position.y, e.G.position.z + .03), 2, 1.6, e.b.glow); $('fade').style.background = e.b.glow; $('fade').style.opacity = ease((going - .62) / .3); if (going > 1 && !gone) { gone = true; location.href = e.b.url; } }
    camera.up.set(0, 1, 0); if (going) { const f = ease((going - .2) / .4); look.lerp(V(sel.G.position.x + sel.d / 2, sel.G.position.y, sel.G.position.z), f); } camera.lookAt(look);
    fill.forEach((f) => { if (f.wob || f.v) { f.v += (-f.wob * 260 - f.v * 9) * dt; f.wob += f.v * dt; if (Math.abs(f.wob) + Math.abs(f.v) < .004) f.wob = f.v = 0; f.wob = clamp(f.wob, -.03, .22); seat(f, Math.max(0, f.wob) * .12); A.instanceMatrix.needsUpdate = B.instanceMatrix.needsUpdate = true; moon.shadow.needsUpdate = true; } });
    const fl = (.86 + .14 * Math.sin(t * 11) * Math.sin(t * 7.3 + 1) + .05 * Math.sin(t * 23)); flame.material.uniforms.k.value += (burning * on - flame.material.uniforms.k.value) * Math.min(1, dt * 7); const K = flame.material.uniforms.k.value; flame.material.uniforms.t.value = t; flame.material.uniforms.w.value = -sway.x * .12; flame.lookAt(camera.position.x, flame.position.y, camera.position.z); fire.intensity = 1.15 * fl * K; wax.userData.wax.rlWax.value = 1.5 * fl * K;
    const dim = sel ? 1 - .55 * ease(sel.pick) : 1; lamp.intensity = 34 * on * (sel ? .55 : 1); const far = view.z - D, hy = Math.tan(camera.fov * Math.PI / 360) * far; lamp.position.set(camera.position.x + .35, camera.position.y + .42, view.z - .15); const tx = sel && !going ? mix(sway.x * hy * camera.aspect, camera.position.x, ease(sel.pick)) : sway.x * hy * camera.aspect; lamp.target.position.set(tx, view.y + sway.y * hy * .9, D); lamp.angle = .24; moon.intensity = 4.2 * dim * ease(t / 1.5); scene.environmentIntensity = .85 * dim;
    for (let i = 0; i < ND; i++) { const q = dust[i]; if (!q) continue; q.t += dt; if (q.t > q.d) { dp[i * 3 + 1] = -9; dust[i] = null; continue; } q.vx *= 1 - dt * 1.2; q.vy += (-.03 - q.vy) * dt * 1.4; q.vz *= 1 - dt * 1.5; q.x += q.vx * dt; q.y += q.vy * dt; q.z += q.vz * dt; dp[i * 3] = q.x; dp[i * 3 + 1] = q.y; dp[i * 3 + 2] = q.z; } dg.attributes.position.needsUpdate = true; shaft.update(camera, t);
  }
  function frame(n) { const dt = Math.min(.05, (n - last) / 1000 || 0); last = n; step_(dt); finish.render(); slow(); slow2?.(); }
  window.shelf = { step: step_, draw: () => finish.render(), take: (i) => take(books[i]), put, open, hoverOn: (i) => { hover = i < 0 ? null : books[i]; }, aim, books, get going() { return going; }, scene, renderer, setGo: (g) => { going = g; }, xy: (i) => { const p = books[i].home.clone().project(camera); return [(p.x + 1) / 2 * innerWidth, (1 - p.y) / 2 * innerHeight]; } };
  if (!window.TEST) renderer.setAnimationLoop(frame);
}
start().catch((e) => { console.error(e); document.body.classList.add('plain'); });
{ const l = $('list'); for (const b of BOOKS) { const a = document.createElement('a'); a.href = b.url; a.innerHTML = `<b></b><i></i>`; a.firstChild.textContent = b.title; a.lastChild.textContent = b.author; a.addEventListener('focus', () => window.openBook?.(b.id)); l.append(a); } }
