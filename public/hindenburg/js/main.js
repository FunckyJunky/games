import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { HOLES, setLook, wearOn, makeTextures, initAtlas, makeMaterials, atlasTex, M, T, R, Y0, RINGS, TAIL, NOSE, D2R, floors, solids, lamps, links, keelY } from './core.js';
import { paintAll } from './paint.js';
import { buildSkin, buildLetters, buildFrame, buildCells, buildFins, buildPods, PODS, PDOOR, HATCH, HATCH2 } from './hull.js';
import { buildDecks } from './decks.js';
import { buildCar, drawDials, luiks } from './car.js';
import { buildKeel } from './keel.js';
import { buildHangar, H } from './hangar.js';
import { PLACES } from './places.js';
import { buildProps } from './props.js';
import { ROOMS, roomAt, spotAt, tell } from './people.js'; import { tipAt, TIPS } from './tips.js';
import { makePost } from './post.js';

const $ = s => document.querySelector(s), KEY = 'hindenburg.v1', touch = matchMedia('(pointer:coarse)').matches;
const S = Object.assign({ mode: 'orbit', layer: 'skin', doors: true, hour: 10.5, night: false, run: false, seen: false, place: 0, warm: true }, (() => { try { return JSON.parse(localStorage.getItem(KEY)); } catch { return {}; } })());
const q = new URLSearchParams(location.search), TEST = q.has('test'); if (q.has('at')) S.place = Math.max(0, PLACES.findIndex(p => p.id == q.get('at'))); else S.place = 0;
S.fpv = false;
const save = () => { try { localStorage.setItem(KEY, JSON.stringify(S)); } catch { } };

/* ---------- side view of the ship, for the loading page and the strip ---------- */
const outline = (X, Y) => { const u = [], d = []; for (let x = TAIL; x <= NOSE; x += 2.45) { u.push(`${X(x).toFixed(1)},${Y(R(x)).toFixed(1)}`); d.unshift(`${X(x).toFixed(1)},${Y(-R(x)).toFixed(1)}`); } return 'M' + u.join('L') + 'L' + d.join('L') + 'Z'; };
const finPath = (X, Y, s) => `M${X(53)},${Y(s * R(53))}C${X(44)},${Y(s * 19)} ${X(40)},${Y(s * 21.5)} ${X(35)},${Y(s * 21.6)}L${X(15.6)},${Y(s * 21.6)}L${X(14)},${Y(s * 7.5)}Z`;
{ const X = x => x, Y = y => 26 - y; $('#loadship').innerHTML = `<g fill="none" stroke="#1b2630" stroke-width=".7"><path d="${outline(X, Y)}"/><path d="${finPath(X, Y, 1)}"/><path d="${finPath(X, Y, -1)}"/>${RINGS.map(r => `<path stroke-width=".3" d="M${r},${Y(R(r))}V${Y(-R(r))}"/>`).join('')}<path d="M200,${Y(-17.6)}l1.5,2.6h7l1.2,-4"/></g>`; }

/* ---------- renderer ---------- */
const canvas = $('#view'), renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
let dpr = Math.min(devicePixelRatio || 1, touch ? 1.75 : 2); renderer.setPixelRatio(dpr); renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFShadowMap;  renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.localClippingEnabled = true;
const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(58, 1, .06, 1800), orbit = new OrbitControls(camera, canvas); orbit.enableDamping = true; orbit.dampingFactor = .07; orbit.maxPolarAngle = Math.PI * .497; orbit.minDistance = 3; orbit.maxDistance = 330; orbit.zoomSpeed = .9;
const say = t => { $('#loadT').textContent = t; return new Promise(r => TEST ? r() : requestAnimationFrame(() => setTimeout(r, 0))); };

const ship = new THREE.Group(); ship.position.y = Y0; scene.add(ship);
const sun = new THREE.DirectionalLight('#fff0d4', 4.2), hemi = new THREE.HemisphereLight('#dfe8ee', '#77705f', 1.0); scene.add(sun, sun.target, hemi);
const sky = new THREE.Mesh(new THREE.SphereGeometry(1500, 32, 16), new THREE.ShaderMaterial({ side: THREE.BackSide, depthWrite: false, fog: false, uniforms: { a: { value: new THREE.Color('#7fa6c9') }, b: { value: new THREE.Color('#e8e3d2') } }, vertexShader: 'varying vec3 p;void main(){p=normalize(position);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: 'varying vec3 p;uniform vec3 a,b;void main(){gl_FragColor=vec4(mix(b,a,pow(clamp(p.y*1.6+.04,0.,1.),.55)),1.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}' })); scene.add(sky);
let P = {}, env = {};
const pool = []; for (let i = 0; i < (touch ? 4 : 8); i++) { const l = new THREE.PointLight('#fff', 0, 9, 2); if (i < (touch ? 1 : 5)) { l.castShadow = true; l.shadow.mapSize.setScalar(touch ? 512 : 768); l.shadow.bias = -.003; l.shadow.normalBias = .018; l.shadow.radius = 3.5; l.shadow.camera.near = .05; l.shadow.autoUpdate = false; } scene.add(l); pool.push(l); }

function makeEnv() { // what the metal reflects: the hall with its windows, by day and by night
  const pm = new THREE.PMREMGenerator(renderer); for (const n of [0, 1]) { const s = new THREE.Scene(), add = (c, i, x, y, z, a, b, d) => { const m = new THREE.Mesh(new THREE.BoxGeometry(a, b, d), new THREE.MeshBasicMaterial({ color: new THREE.Color(c).multiplyScalar(i) })); m.position.set(x, y, z); s.add(m); }; const room = new THREE.Mesh(new THREE.BoxGeometry(60, 30, 40), new THREE.MeshBasicMaterial({ color: n ? '#14171b' : '#6f7574', side: THREE.BackSide })); room.position.y = 5; s.add(room); add('#8a867c', n ? .12 : .8, 0, -9.6, 0, 60, .5, 40); for (const z of [-19.6, 19.6]) for (const y of [0, 9]) add('#dfeaf0', n ? .05 : 3.4, 0, y, z, 56, 3.4, .3); add('#f1f4f2', n ? .06 : 4.5, 0, 19, 8, 56, .3, 5); add('#f1f4f2', n ? .06 : 4.5, 0, 19, -8, 56, .3, 5); add('#fff4dd', n ? .1 : 5, 29.6, 2, 0, .3, 18, 30); if (n) for (let i = -2; i < 3; i++) for (const z of [-13, 13]) add('#ffdca0', 9, i * 11, 14, z, 2, .3, 2); env[n] = pm.fromScene(s, .03).texture; } }

let parts = [];
async function build() {
  makeTextures(); initAtlas(); makeMaterials(); paintAll(); makeEnv();
  await say('Bending the rings'); P.frame = buildFrame(ship);
  await say('Stretching the cotton skin'); P.skin = buildSkin(ship); P.fins = buildFins(ship); P.letters = await buildLetters(ship);
  await say('Hanging the sixteen gas cells'); P.cells = buildCells(ship);
  drawDials(); await say('Fitting the engines'); P.pods = buildPods(ship);
  await say('Furnishing the passenger decks'); P.decks = buildDecks(ship);
  await say('Setting the instruments'); P.car = buildCar(ship); P.keel = buildKeel(ship); P.props = buildProps(ship);
  await say('Building the hangar'); P.hall = buildHangar(scene); atlasTex.needsUpdate = true;
  // the cut runs along the middle; the side you look from is taken away
  const cut = [P.skin, P.letters, P.cells, P.frame, P.decks.CW]; for (const g of cut) g.traverse(o => { if (o.material) { if (![M.skin, M.skinIn, M.cell, M.girder, M.wire].includes(o.material)) { const w = o.material.userData.wear; o.material = o.material.clone(); if (w) wearOn(o.material, ...w); } parts.push(o.material); } });
  for (const m of P.hall.HB.children) if (['hgirder', 'hsteel', 'plank', 'brick'].some(k => m.name.endsWith(':' + k))) { m.material = m.material.clone(); m.material.clippingPlanes = [hallPlane]; }
  parts = [...new Set(parts)]; P.finframe = P.fins.finframe;
}
let cur = -1; const hallPlane = new THREE.Plane(new THREE.Vector3(0, 0, -1), 999), plane = new THREE.Plane(new THREE.Vector3(0, 0, -1), 0); let cutSide = 1;

/* ---------- switches ---------- */
function setLayer(l) {
  S.layer = l; const skin = l == 'skin' || l == 'cut'; P.skin.visible = P.letters.visible = skin; P.fins.G.visible = skin; P.finframe.visible = !skin; P.cells.visible = l != 'frame'; P.frame.visible = l != 'cells' || true;
  for (const m of parts) { m.clippingPlanes = l == 'cut' ? [plane] : null; m.clipShadows = true; m.needsUpdate = true; } for (const p of PODS) { p.shellMesh.visible = l == 'skin' || l == 'cells' || (l == 'cut' && p.s < 0 == cutSide > 0); }
  document.querySelectorAll('#tools [data-l]').forEach(b => b.classList.toggle('on', b.dataset.l == l)); sun.shadow.needsUpdate = true; save();
}
let doorT = 1; function setDoors(v, now) { S.doors = v; if (now) doorT = v ? 1 : 0; $('#tDoor').classList.toggle('on', v); save(); }
// time of day: the sun goes round, its light comes in through the windows of the hall and of the ship
const sunDir = new THREE.Vector3(), mix = (a, b, t) => new THREE.Color(a).lerp(new THREE.Color(b), Math.max(0, Math.min(1, t))); let dayK = 1;
function setHour(h) {
  S.hour = h; const t = (h - 6) / 13, up = Math.sin(Math.PI * t) * .9 + .05, night = h < 5.6 || h > 19.4; dayK = Math.max(0, Math.min(1, (up + .05) * 3.2)); S.night = night;
  if (night) sunDir.set(.45, .75, .5).normalize(); else sunDir.set(.3, Math.max(.12, up), Math.cos(Math.PI * t)).normalize();
  if (!night) { const k = Math.min(1, Math.max(0, up * 2.2)); sun.color.copy(mix('#ff9a4a', '#fff1d8', k)); sun.intensity = 5.6 * (.35 + .65 * k); } else { sun.color.set('#8fa9d8'); sun.intensity = .3; }
  scene.environment = env[night ? 1 : 0]; M.pane.color.copy(night ? new THREE.Color('#141d2b') : mix('#e7a36c', '#d3e0e6', up * 2.4)); M.lamp.color.set('#fff0cc').multiplyScalar(2.6); sky.material.uniforms.a.value.copy(night ? new THREE.Color('#070c16') : mix('#5f7f9f', '#6f9cc4', up * 2)); sky.material.uniforms.b.value.copy(night ? new THREE.Color('#1a2434') : mix('#f0b07a', '#e6e2d2', up * 2.2)); renderer.toneMappingExposure = night ? 1.05 : .92;
  $('#tNight').classList.toggle('on', night); $('#hour').value = h; $('#clock').textContent = `${h | 0}:${String((h % 1) * 60 | 0).padStart(2, '0')}`; focusAt.set(1e9, 0, 0); save();
}
// the shadow map follows you: the whole ship from far away, a few metres round you inside, so window bars throw sharp shadows
const focusAt = new THREE.Vector3(1e9, 0, 0), fc = new THREE.Vector3(); let focusR = 0;
function sunFocus() {
  const inside = S.mode == 'walk' && me.p.y > .3; let R = 150, y = 24; if (inside) { R = 13; fc.set(me.p.x, me.p.y + 1, me.p.z); } else if (S.mode == 'walk') { R = 58; fc.set(me.p.x, 14, 0); } else { const d = camera.position.distanceTo(orbit.target); R = Math.max(12, Math.min(150, d * 1.05)); fc.copy(orbit.target); if (R > 110) fc.set(125, 22, 0); }
  if (Math.abs(R - focusR) < R * .12 && focusAt.distanceTo(fc) < R * .28) return; focusR = R; focusAt.copy(fc);
  sun.target.position.copy(fc); sun.position.copy(fc).addScaledVector(sunDir, 260); sun.target.updateMatrixWorld(); sun.updateMatrixWorld(); const c = sun.shadow.camera; c.left = -R; c.right = R; c.top = R * (R > 100 ? .75 : 1); c.bottom = -c.top; c.near = 10; c.far = 460; c.updateProjectionMatrix(); sun.shadow.bias = R < 20 ? -.0003 : -.0005; sun.shadow.normalBias = R < 20 ? .022 : R < 70 ? .05 : .12; sun.shadow.needsUpdate = true;
}
function setStyle(v) { S.warm = v; setLook(v); P.decks.L36.visible = !v; P.decks.LW.visible = v; P.skin.userData.b36.visible = !v; for (const m of parts) if (m.name == 'dado' || m.name == 'fabric') { const o = M[m.name]; m.color.copy(o.color); m.map = o.map; m.roughness = o.roughness; m.needsUpdate = true; } $('#tOld').classList.toggle('on', !v); if (cur >= 0) caption(cur); save(); }
const setRun = v => { S.run = v; $('#tRun').classList.toggle('on', v); save(); };

/* ---------- walking ---------- */
const EYE = 1.64, me = { p: new THREE.Vector3(230, 0, 14), yaw: 3.6, pitch: 0, v: new THREE.Vector2(), bob: 0 }; let busy = false;
function floorAt(x, z, y) { let best = y < .75 ? 0 : NaN; for (const f of floors) { if (x < f.x0 || x > f.x1 || z < f.z0 || z > f.z1) continue; const h = f.y(x, z); if (h <= y + .5 && h >= y - .75 && !(h <= best)) best = h; } return best; }
// Where a body fits: worked out beforehand from the drawn geometry itself (see README, walk.bin), so nothing can be walked through.
const baked = new Set(), GR = .07, bk = (a, l, c) => (a * 8192 + c + 4096) * 128 + l;
const loadWalk = async () => { try { const d = new Int16Array(await (await fetch(new URL('walk.bin' + new URL(import.meta.url).search, import.meta.url))).arrayBuffer()); for (let i = 0; i < d.length; i += 3) baked.add(bk(d[i], d[i + 1], d[i + 2])); } catch (e) { console.warn('walk.bin', e.message); } };
function blocked(x, z, y) { if (!baked.size) return false; if (y < .3) return baked.has(bk(Math.floor(x / .2), 0, Math.floor(z / .2))); const a = Math.round(x / GR), c = Math.round(z / GR), l = Math.round((y - .07) / .4), m = Math.round((y + .07) / .4); return baked.has(bk(a, l, c)) || m != l && baked.has(bk(a, m, c)); }
function hits(x, z, y) { if (blocked(x, z, y)) return true; const r = y < .3 ? .32 : .14; for (const s of solids) if (x > s[0] - r && x < s[1] + r && z > s[2] - r && z < s[3] + r && y + .35 < s[5] && y + 1.55 > s[4]) return true; return false; }
// nearest spot where a body fits, so that a jump or a ladder never ends inside something
function settle() { const p = me.p; if (!hits(p.x, p.z, p.y)) return; for (let d = .07; d < 1.3; d += .07) for (let i = 0; i < 16; i++) { const x = p.x + Math.cos(i * .3927) * d, z = p.z + Math.sin(i * .3927) * d, h = floorAt(x, z, p.y); if (!Number.isNaN(h) && !hits(x, z, h)) { p.set(x, h, z); return; } } }
function tryMove(dx, dz) { const p = me.p, x = p.x + dx, z = p.z + dz, h = floorAt(x, z, p.y); if (Number.isNaN(h) || hits(x, z, h) && !hits(p.x, p.z, p.y)) return false; p.set(x, h, z); return true; }
function walk(dt) {
  if (climb) climbing(dt); const [f, s, run] = climb ? [0, 0, 0] : stick(); const low = keys.KeyC && S.fpv || pad.low || me.duck, sp = low ? 1.2 : S.fpv && me.p.y > .3 ? (run ? 4.8 : 2.4) : (run ? 9 : 2.3) * (me.p.y < .3 && run ? 1.8 : 1), c = Math.cos(me.yaw), n = Math.sin(me.yaw), tx = (c * f - n * s) * sp, tz = (n * f + c * s) * sp; me.v.x += (tx - me.v.x) * Math.min(1, dt * 10); me.v.y += (tz - me.v.y) * Math.min(1, dt * 10);
  let dx = me.v.x * dt, dz = me.v.y * dt; const mv0 = Math.hypot(me.v.x, me.v.y), k = Math.max(1, Math.ceil(Math.hypot(dx, dz) / .07)); if (!climb && mv0 > 1e-4) for (let i = 0; i < k; i++) if (!tryMove(dx / k, dz / k)) { const q = Math.hypot(dx, dz), ux = dx / q, uz = dz / q; let ok = 0; // a doorway a little to one side: step across to it
    for (const o of [.07, -.07, .14, -.14, .21, -.21, .28, -.28]) { const X = me.p.x - uz * o, Z = me.p.z + ux * o, g = floorAt(X + ux * .3, Z + uz * .3, me.p.y); if (hits(X, Z, me.p.y) || Number.isNaN(g) || [.1, .2, .3].some(e => hits(X + ux * e, Z + uz * e, me.p.y))) continue; const e = Math.sign(o) * Math.min(Math.abs(o), q / k); if (tryMove(-uz * e, ux * e)) { ok = 1; break; } }
    if (!ok) tryMove(dx / k, 0) || tryMove(0, dz / k); }
  me.p.x = Math.min(395, me.p.x); const mv = Math.hypot(me.v.x, me.v.y); me.bob += mv * dt * 4.2; me.eye = me.eye == null ? me.p.y : me.eye + (me.p.y - me.eye) * Math.min(1, dt * 12);
  me.low = (me.low || 0) + ((low ? .72 : 0) - (me.low || 0)) * Math.min(1, dt * 11); if (me.jy > 0 || me.vy > 0) { me.jy += me.vy * dt; me.vy -= 9.8 * dt; if (me.jy <= 0) { me.jy = me.vy = 0; } }
  camera.position.set(me.p.x, me.eye + EYE - me.low + (me.jy || 0) + Math.sin(me.bob) * .012 * Math.min(1, mv), me.p.z); camera.rotation.set(0, 0, 0); camera.lookAt(camera.position.x + Math.cos(me.yaw) * Math.cos(me.pitch), camera.position.y + Math.sin(me.pitch), camera.position.z + Math.sin(me.yaw) * Math.cos(me.pitch));
  // ladders and gangways
  whereAmI(.02); if (climb) return; let L = null, bd = 1.35, lim; for (const l of links) for (const e of ['a', 'b']) { const t = l[e], d = Math.hypot(t[0] - me.p.x, t[2] - me.p.z); if (Math.abs(t[1] + Y0 - me.p.y) < .7 && d < bd && d < ((e == 'b' ? l.rb : l.ra) || 9)) { bd = d; L = [l, e]; } } const id = L ? links.indexOf(L[0]) + L[1] : ''; if (id != link.id) { link = { id, L }; $('#go').hidden = !L; if (L) $('#go').innerHTML = (S.fpv ? (touch ? 'Climb' : 'E') : (L[1] == 'a' ? L[0].up : L[0].down) + (touch ? '' : '<small>E</small>')); }
}
let link = { id: '' };
async function fade(f) { if (busy) return; busy = true; $('#fade').classList.add('on'); await new Promise(r => setTimeout(r, 300)); f(); await new Promise(r => setTimeout(r, 90)); $('#fade').classList.remove('on'); busy = false; }
// ladders are climbed for real: to the foot, up the rungs, off at the top
let climb = null;
function take() { if (!link.L || climb) return; const [l, e] = link.L, t = l[e == 'a' ? 'b' : 'a'], p = me.p, ls = l.l || [t[0], t[2]], y1 = t[1] + Y0; climb = { luik: l.luik, pts: [p.clone(), new THREE.Vector3(ls[0], p.y, ls[1]), new THREE.Vector3(ls[0], y1, ls[1]), new THREE.Vector3(t[0], y1, t[2])], i: 0, v: Math.abs(y1 - p.y) > 8 ? 4.2 : 1.9 }; me.v.set(0, 0); caption(null); $('#go').hidden = true; link = { id: '' }; }
function climbing(dt) { const c = climb, b = c.pts[c.i + 1]; let s = (c.i == 1 ? c.v : 1.6) * dt; const d = me.p.distanceTo(b); if (d <= s) { me.p.copy(b); if (++c.i >= c.pts.length - 1) { climb = null; const h = floorAt(me.p.x, me.p.z, me.p.y); if (!Number.isNaN(h)) me.p.y = h; settle(); } } else me.p.addScaledVector(b.clone().sub(me.p), s / d); me.eye = me.p.y; me.bob += c.i == 1 ? dt * 7 : dt * 5; }

/* ---------- places ---------- */
let fovP = 0; function setMode(m) { S.mode = m; orbit.enabled = m == 'orbit'; camera.near = m == 'walk' ? .05 : .4; camera.fov = m == 'walk' ? (S.fpv ? 74 : Math.max(fovP, innerWidth < innerHeight ? 74 : 66)) : (innerWidth < innerHeight ? 62 : 48); camera.updateProjectionMatrix(); document.querySelectorAll('#mode button').forEach(b => b.classList.toggle('on', b.dataset.m == m)); if (m == 'orbit') { $('#go').hidden = true; link = { id: '' }; } for (const k of ['shell', 'shellB', 'pane']) { M[k].side = m == 'walk' ? THREE.DoubleSide : THREE.BackSide; M[k].needsUpdate = true; } $('#joy').hidden = true; save(); }
function caption(i) { cur = i == null ? -1 : i; if (i == null) return; const p = PLACES[i]; $('#info b').textContent = p.n; $('#info span').textContent = S.warm && p.tw || p.t; S.place = i; save(); }
function jump(i) {
  i = (i + PLACES.length) % PLACES.length; const p = PLACES[i]; caption(i); $('#dock').classList.remove('min');
  if (p.o) { setMode('orbit'); if (S.layer == 'cut' || S.layer == 'frame' || S.layer == 'cells') { } orbit.target.set(...p.o[0]); camera.position.set(...p.o[1]); if (innerWidth < innerHeight) { const k = p.id == 'bow' ? 1.25 : 1.45; camera.position.sub(orbit.target).multiplyScalar(k).add(orbit.target); } orbit.update(); }
  else { const [x, y, z, a, b] = p.w; fovP = p.f || 0; setMode('walk'); let yy = y == null ? 0 : p.k ? NaN : y + Y0, zz = z; if (p.pod != null) { const q = PODS[p.pod]; yy = q.y - 1 + Y0; zz = q.z; } if (Number.isNaN(yy)) yy = keelY(x) + Y0; me.p.set(x, yy, zz); const h = floorAt(x, zz, yy); if (!Number.isNaN(h)) me.p.y = h; else console.warn('no floor at', p.id); settle(); me.yaw = a * D2R; me.pitch = b * D2R; me.v.set(0, 0); me.eye = null; climb = null; if (S.layer != 'skin') setLayer('skin'); }
}
const go = i => fade(() => jump(i));
// the people aboard: a list by room, and a card for whoever lives where you stand
const esc = t => t.replace(/[&<]/g, c => c == '&' ? '&amp;' : '&lt;'), roomCard = (rm, one) => { $('#info b').textContent = one ? `${one.name} · ${rm.n}` : rm.n; $('#info span').innerHTML = (one ? [one] : rm.who).map(p => (one ? '' : `<em>${esc(p.name)}</em> `) + esc(tell(p))).join('<br>'); };
function visit(i, j, k) { const r = ROOMS[i], who = r.who[j], spot = k && (who.seat || who.post), w = spot ? spot.w : r.w; fovP = 80; if (S.layer != 'skin') setLayer('skin'); me.p.set(w[0], w[1] + Y0, w[2]); const h = floorAt(w[0], w[2], w[1] + Y0); if (!Number.isNaN(h)) me.p.y = h; settle(); me.yaw = w[3] * D2R; me.pitch = w[4] * D2R; me.v.set(0, 0); me.eye = null; climb = null; setMode('walk'); here = spot ? who : r; cur = -1; roomCard(spot ? { n: spot.say } : r, who); relight(); }
function openPeople() { const G = {}; ROOMS.forEach((r, i) => (G[r.g] ||= []).push([r, i])); const n = ROOMS.reduce((a, r) => a + r.who.length, 0); $('#list>div').innerHTML = `<p>${n} aboard: 50 passengers in 25 cabins, and 60 crew. Everyone is invented. Tap a name for the berth, Seat or Post for where they sit or work.</p>` + Object.entries(G).map(([g, l]) => `<h2>${g}</h2><ul class="folk">${l.map(([r, i]) => `<li><b>${esc(r.n)}</b>${r.who.map((p, j) => `<button data-r="${i}" data-j="${j}">${esc(p.name)}<small>${esc(p.work)}</small></button><button class="sp" data-r="${i}" data-j="${j}" data-k="1">${p.seat ? 'Seat' : 'Post'}</button>`).join('')}</li>`).join('')}</ul>`).join(''); $('#list').hidden = false; }
let here = null, hereT = 0; const whereAmI = dt => { if ((hereT += dt) < .25 || S.mode != 'walk') return; hereT = 0; const s = spotAt(me.p), r = s || roomAt(me.p); if (r != here) { here = r; if (r && !S.fpv) s ? roomCard({ n: (s.seat || s.post).say }, s) : roomCard(r); } }, whoFPV = () => { const s = spotAt(me.p), r = s ? { n: (s.seat || s.post).say, who: [s] } : roomAt(me.p), k = $('#keys'); if (!r) return; k.innerHTML = `<b>${esc(r.n)}</b>\n` + r.who.map(p => `<b>${esc(p.name)}</b>, ${esc(tell(p))}`).join('\n'); k.hidden = false; clearTimeout(S.kt); S.kt = 0; whoFPV.t = setTimeout(() => k.hidden = true, 9000); };
function openList() { const w = $('#list>div'), G = {}; PLACES.forEach((p, i) => (G[p.g] ||= []).push([p, i])); w.innerHTML = Object.entries(G).map(([g, l]) => `<h2>${g}</h2><ul>${l.map(([p, i]) => `<li><button data-i="${i}" class="${i == cur ? 'on' : ''}">${p.n}</button></li>`).join('')}</ul>`).join('') + '<p>Built from the deck plans, drawings and photographs on airships.net, the Zeppelin Museum Friedrichshafen’s article and Albert Ehrle’s 1938 paper (NASA TM-76143). The warm wood and bare metal look follows the pictures supplied for it; the “1936” button shows the colours of the period photographs: cream silk, red and brown cloth, blue girders. The wall paintings are redrawn, not copied. Places the photographs don’t show (parts of the keel, the inside of the fins, the hangar’s ironwork) are filled in to fit. The swastikas she carried on her fins are left off.</p>'; $('#list').hidden = false; w.scrollTop = 0; }

/* ---------- the strip ---------- */
const strip = $('#strip'), sc = strip.getContext('2d'); let SX, SY;
function drawStrip() {
  const w = strip.clientWidth, h = strip.clientHeight, d = Math.min(2, devicePixelRatio || 1); if (!w) return; if (strip.width != w * d | 0) { strip.width = w * d; strip.height = h * d; } const g = sc; g.setTransform(d, 0, 0, d, 0, 0); g.clearRect(0, 0, w, h); const k = Math.min((w - 28) / 250, (h - 16) / 47), ox = (w - 250 * k) / 2; SX = x => ox + (x + .5) * k; SY = y => (h - 12) / 2 + 1 - y * k;
  const ph = p => new Path2D(p); g.lineWidth = 1; g.strokeStyle = '#1b2630'; g.fillStyle = '#d5d5cc'; for (const s of [1, -1]) { const p = ph(finPath(SX, SY, s)); g.fill(p); g.stroke(p); } const o = ph(outline(SX, SY)); g.fill(o); g.stroke(o); g.lineWidth = .5; g.globalAlpha = .45; for (const r of RINGS) { g.beginPath(); g.moveTo(SX(r), SY(R(r))); g.lineTo(SX(r), SY(-R(r))); g.stroke(); } g.beginPath(); g.moveTo(SX(20), SY(0)); g.lineTo(SX(233), SY(0)); g.stroke(); g.globalAlpha = 1;
  g.fillStyle = '#1b2630'; g.fillRect(SX(173), SY(-13.7), 15 * k, 2.2 * k); g.globalAlpha = .55; g.fillRect(SX(173), SY(-16.4), 15 * k, 2 * k); g.globalAlpha = 1; g.beginPath(); g.moveTo(SX(200.2), SY(-17.7)); g.lineTo(SX(202), SY(-20.4)); g.lineTo(SX(208.4), SY(-20.4)); g.lineTo(SX(209.6), SY(-16.6)); g.fill(); for (const p of [PODS[0], PODS[2]]) { g.beginPath(); g.ellipse(SX(p.x), SY(p.y), 3.1 * k, 1.4 * k, 0, 0, 7); g.fill(); g.fillRect(SX(p.x - 3.6), SY(p.y + 3), Math.max(1, .3 * k), 6 * k); }
  g.font = '400 10px Jost,sans-serif'; g.fillStyle = '#5f6a70'; g.textAlign = 'center'; { let lx = -99; for (const r of RINGS) if (SX(r) - lx > 27) { g.fillText(r, SX(r), h - 2); lx = SX(r); } }
  const c = S.mode == 'walk' ? me.p : orbit.target, x = Math.max(-4, Math.min(253, c.x)), y = S.mode == 'walk' ? Math.max(-23, me.p.y + 1 - Y0) : c.y - Y0; g.fillStyle = '#a3171b'; g.strokeStyle = '#efe7d3'; g.lineWidth = 2; g.beginPath(); g.arc(SX(x), SY(y), 5.5, 0, 7); g.fill(); g.stroke();
}
strip.addEventListener('pointerdown', e => { const r = strip.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top; let b = -1, bd = 1e9; PLACES.forEach((p, i) => { const X = p.w ? p.w[0] : p.o[0][0], Y = p.pod != null ? PODS[0].y : p.k ? keelY(X) : p.w ? (p.w[1] ?? -22) : p.o[0][1] - Y0; const d = Math.hypot(SX(X) - x, (SY(Y) - y) * .8) + (i == cur ? 3 : 0) + (p.id == 'bow' ? 26 : 0); if (d < bd) { bd = d; b = i; } }); go(b); });

/* ---------- input ---------- */
const keys = {}, js = { on: 0, id: null, x: 0, y: 0, dx: 0, dy: 0 }; let look = null;
const stick = () => { let f = (keys.KeyW || keys.ArrowUp ? 1 : 0) - (keys.KeyS || keys.ArrowDown ? 1 : 0), s = (keys.KeyD ? 1 : 0) - (keys.KeyA ? 1 : 0), run = keys.ShiftLeft || keys.ShiftRight; if (js.on) { f -= js.dy; s += js.dx; if (Math.hypot(js.dx, js.dy) > .97) run = me.p.y < .3; } f += pad.f; s += pad.s; run ||= pad.run; const l = Math.hypot(f, s); return l > 1 ? [f / l, s / l, run] : [f, s, run]; };
const pad = { f: 0, s: 0, run: 0, b: {} };
function gamepad(dt) { const g = [...(navigator.getGamepads?.() || [])].find(Boolean); if (!g) return; const dz = v => Math.abs(v) < .14 ? 0 : (v - Math.sign(v) * .14) / .86, press = (i, f) => { const p = g.buttons[i]?.pressed; if (p && !pad.b[i]) f(); pad.b[i] = p; }; const ax = g.axes.map(dz);
  if (S.mode == 'walk') { pad.f = -ax[1]; pad.s = ax[0]; pad.run = g.buttons[7]?.value > .4 || g.buttons[10]?.pressed; me.yaw += (ax[2] || 0) * dt * 2.3; me.pitch = Math.max(-1.45, Math.min(1.45, me.pitch - (ax[3] || 0) * dt * 1.7)); } else { const o = camera.position.clone().sub(orbit.target), sp = new THREE.Spherical().setFromVector3(o); sp.theta -= (ax[2] || 0) * dt * 1.6; sp.phi = Math.max(.12, Math.min(1.56, sp.phi - (ax[3] || 0) * dt)); sp.radius = Math.max(3, Math.min(330, sp.radius * (1 + ((g.buttons[6]?.value || 0) - (g.buttons[7]?.value || 0)) * dt * 1.4))); const r = new THREE.Vector3(1, 0, 0).applyQuaternion(camera.quaternion), fw = new THREE.Vector3(-r.z, 0, r.x).negate(); orbit.target.addScaledVector(r, ax[0] * dt * sp.radius * .5).addScaledVector(fw, -(ax[1] || 0) * dt * sp.radius * .5 * -1 * -1); camera.position.setFromSpherical(sp).add(orbit.target); }
  if (S.fpv) { pad.low = g.buttons[1]?.pressed; press(0, () => link.L ? take() : hop()); press(3, take); press(9, leave); press(8, leave); return; } press(8, enter);
  press(0, take); press(1, () => $('#list').hidden = true); press(2, () => setLayer({ skin: 'cut', cut: 'cells', cells: 'frame', frame: 'skin' }[S.layer])); press(3, () => toggleMode()); press(4, () => go(cur < 0 ? S.place : cur - 1)); press(5, () => go(cur < 0 ? S.place : cur + 1)); press(12, () => setHour(S.night ? 10.5 : 21.5)); press(13, () => setDoors(!S.doors)); press(9, () => $('#list').hidden ? openList() : $('#list').hidden = true); }
/* ---------- full-screen first person: no panels at all ---------- */
const hop = () => { if (!climb && !(me.jy > 0)) { me.vy = 2.75; me.jy = .001; } };
async function enter() {
  if (S.fpv) return; S.fpv = true; fovP = 0; document.body.classList.add('fpv'); $('#list').hidden = $('#hint').hidden = true; if (S.mode != 'walk' || S.layer != 'skin') { setLayer('skin'); } setMode('walk'); caption(null); canvas.focus();
  try { if (!document.fullscreenElement) await document.documentElement.requestFullscreen({ navigationUI: 'hide' }); } catch (e) { } if (!touch) for (const w of [60, 250, 600, 900]) { await new Promise(r => setTimeout(r, w)); if (!S.fpv || document.pointerLockElement) break; try { await canvas.requestPointerLock(); } catch (e) { } }
  if (!S.knows) { S.knows = true; save(); const k = $('#keys'); k.textContent = touch ? 'Left thumb walks, right thumb looks' : 'WASD walk   Mouse look   Shift run   Space jump   C crouch   E climb, or who lives here   Esc leave'; k.hidden = false; setTimeout(() => k.hidden = true, 6000); }
}
function leave() { if (!S.fpv) return; S.fpv = false; me.duck = false; document.body.classList.remove('fpv'); $('#keys').hidden = true; if (document.pointerLockElement) document.exitPointerLock(); if (document.fullscreenElement) document.exitFullscreen(); setMode('walk'); }
document.addEventListener('pointerlockchange', () => { if (!document.pointerLockElement && S.fpv) leave(); }); document.addEventListener('fullscreenchange', () => { if (!document.fullscreenElement && S.fpv) leave(); });
document.addEventListener('mousemove', e => { if (!S.fpv || document.pointerLockElement != canvas) return; const x = e.movementX, y = e.movementY; if (Math.abs(x) > 400 || Math.abs(y) > 400) return; me.yaw += x * .0021; me.pitch = Math.max(-1.5, Math.min(1.5, me.pitch - y * .0021)); });
function toggleMode(m = S.mode == 'walk' ? 'orbit' : 'walk') { if (m == S.mode) return; fade(() => { if (m == 'walk') { setMode('walk'); if (S.layer != 'skin' && me.p.y > .3) setLayer('skin'); hint(); } else { setMode('orbit'); const p = me.p; orbit.target.set(p.x, p.y + 2, p.z * .3); camera.position.set(p.x + 34, Math.max(9, p.y + 9), (p.z >= 0 ? 1 : -1) * 48); orbit.update(); } }); }
function hint() { if (S.seen) return; S.seen = true; save(); const h = $('#hint'); h.innerHTML = touch ? '<p><b>Left side of the screen:</b> drag to walk.</p><p><b>Right side:</b> drag to look round.</p><p>At a ladder or gangway a red button appears.</p><button>Walk</button>' : '<p><b>WASD</b> to walk, <b>Shift</b> to run, drag the mouse to look.</p><p><b>E</b> at a ladder or gangway. A controller works too.</p><button>Walk</button>'; h.hidden = false; h.querySelector('button').onclick = () => { h.hidden = true; canvas.focus(); }; }
addEventListener('keydown', e => { if (e.metaKey || e.ctrlKey) return; keys[e.code] = true; if (/Arrow|Space/.test(e.code) && S.fpv) e.preventDefault(); if (e.repeat) return; if (e.code == 'KeyF') return S.fpv ? leave() : enter(); if (S.fpv) { if (e.code == 'KeyE' || e.code == 'Enter') link.L ? take() : whoFPV(); if (e.code == 'Space') hop(); if (e.code == 'KeyN') setHour(S.night ? 10.5 : 21.5); if (e.code == 'Escape') leave(); return; } if (e.code == 'KeyE' || e.code == 'Enter' && document.activeElement == canvas) take(); if (e.code == 'KeyO') toggleMode(); if (e.code == 'KeyC') setLayer({ skin: 'cut', cut: 'cells', cells: 'frame', frame: 'skin' }[S.layer]); if (e.code == 'KeyN') setHour(S.night ? 10.5 : 21.5); if (e.code == 'KeyH') document.body.classList.toggle('clean'); if (e.code == 'Escape') $('#list').hidden = true; if (e.code == 'BracketRight') go(cur < 0 ? S.place : cur + 1); if (e.code == 'BracketLeft') go(cur < 0 ? S.place : cur - 1); if (/Arrow|Space/.test(e.code) && document.activeElement == canvas) e.preventDefault(); });
addEventListener('keyup', e => keys[e.code] = false); addEventListener('blur', () => { for (const k in keys) keys[k] = false; });
canvas.addEventListener('pointerdown', e => { if (S.fpv && e.pointerType == 'mouse') { if (document.pointerLockElement == canvas) { if (link.L) take(); return; } canvas.requestPointerLock()?.catch?.(() => { }); } if (S.mode != 'walk') { $('#dock').classList.add('min'); return; } canvas.setPointerCapture(e.pointerId); $('#dock').classList.add('min'); if (e.pointerType == 'touch' && e.clientX < innerWidth * .45 && !js.on) { Object.assign(js, { on: 1, id: e.pointerId, x: e.clientX, y: e.clientY, dx: 0, dy: 0 }); const j = $('#joy'); j.hidden = false; j.style.left = e.clientX + 'px'; j.style.top = e.clientY + 'px'; j.firstChild.style.transform = ''; } else if (!look) look = { id: e.pointerId, x: e.clientX, y: e.clientY }; });
let tipT = 0; const aim = { on: 0, x: 0, y: 0, p: new THREE.Vector2(), o: new THREE.Vector2(), r: new THREE.Raycaster(), q: null }, aimAt = e => { aim.on = 1; aim.x = e.clientX; aim.y = e.clientY; aim.p.set(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2); }; canvas.addEventListener('pointermove', aimAt); canvas.addEventListener('pointerdown', aimAt); canvas.addEventListener('pointerleave', e => { if (e.pointerType == 'mouse') aim.on = 0; });
canvas.addEventListener('pointermove', e => { if (js.on && e.pointerId == js.id) { let x = (e.clientX - js.x) / 52, y = (e.clientY - js.y) / 52; const l = Math.hypot(x, y); if (l > 1) { x /= l; y /= l; } js.dx = x; js.dy = y; $('#joy b').style.transform = `translate(${x * 46}px,${y * 46}px)`; } else if (look && e.pointerId == look.id) { const k = e.pointerType == 'touch' ? .0052 : .0034; me.yaw += (e.clientX - look.x) * k; me.pitch = Math.max(-1.45, Math.min(1.45, me.pitch - (e.clientY - look.y) * k)); look.x = e.clientX; look.y = e.clientY; } });
const up = e => { if (e.pointerId == js.id) { js.on = 0; js.id = null; js.dx = js.dy = 0; $('#joy').hidden = true; } if (look && e.pointerId == look.id) look = null; }; canvas.addEventListener('pointerup', up); canvas.addEventListener('pointercancel', up); canvas.addEventListener('contextmenu', e => e.preventDefault());
document.querySelectorAll('#tools [data-l]').forEach(b => b.onclick = () => { if (S.mode == 'walk' && me.p.y > .3 && b.dataset.l == 'cut') { fade(() => { setLayer('cut'); setMode('orbit'); const p = me.p; orbit.target.set(p.x, p.y + 1, 0); camera.position.set(p.x + 6, p.y + 7, 30); orbit.update(); }); } else setLayer(b.dataset.l); });
$('#tDoor').onclick = () => setDoors(!S.doors); $('#tNight').onclick = () => setHour(S.night ? 10.5 : 21.5); $('#hour').oninput = e => setHour(+e.target.value); $('#tOld').onclick = () => setStyle(!S.warm); $('#tRun').onclick = () => setRun(!S.run); document.querySelectorAll('#mode button').forEach(b => b.onclick = () => toggleMode(b.dataset.m)); $('#prev').onclick = () => go(cur < 0 ? S.place : cur - 1); $('#next').onclick = () => go(cur < 0 ? S.place : cur + 1); $('#info').onclick = openList; $('#go').onclick = take;
$('#tPeople').onclick = openPeople; $('#list').onclick = e => { const q = e.target.closest('[data-r]'); if (q) { $('#list').hidden = true; visit(+q.dataset.r, +q.dataset.j, q.dataset.k); return; } const b = e.target.closest('[data-i]'); if (b) { $('#list').hidden = true; go(+b.dataset.i); } else if (e.target.id == 'list') $('#list').hidden = true; };
$('#tFull').onclick = enter; $('#out').onclick = leave; $('#hop').onpointerdown = e => { e.preventDefault(); hop(); }; $('#duck').onpointerdown = e => { e.preventDefault(); me.duck = !me.duck; $('#duck').classList.toggle('on', me.duck); };

/* ---------- the loop ---------- */
function resize() { renderer.setSize(innerWidth, innerHeight, false); camera.aspect = innerWidth / innerHeight; setMode(S.mode); drawStrip(); }
let near = [], lt = 0;
function relight() { const c = camera.position; near = lamps.map(l => [l.p.distanceToSquared(c) / (l.d * l.d) * (l.d > 20 ? 6 : 1), l]).filter(a => a[0] < 9).sort((a, b) => a[0] - b[0]).slice(0, pool.length).map(a => a[1]); const free = [...near]; for (const l of pool) { const i = free.indexOf(l.userData.l); if (i >= 0) free.splice(i, 1); else l.userData.l = null; } { const s = pool.filter(l => l.castShadow), top = near.slice(0, s.length); for (const n of top) if (!s.some(l => l.userData.l == n)) { const l = s.find(l => !top.includes(l.userData.l)); if (l) { const o = pool.find(p => p.userData.l == n); if (o) o.userData.l = null; else free.splice(free.indexOf(n), 1); l.userData.l = n; l.position.copy(n.p); l.color.copy(n.c); l.distance = n.d; l.intensity = 0; l.shadow.camera.far = n.d; l.shadow.needsUpdate = true; } } }
  for (const l of pool) if (!l.userData.l && free.length && !l.castShadow) { const n = l.userData.l = free.shift(); l.position.copy(n.p); l.color.copy(n.c); l.distance = n.d; l.intensity = 0; } }
let fx = !q.has('plain'), post; const draw = () => fx ? post.render(scene, camera) : renderer.render(scene, camera);
const LAMP = 1.55; /* lamps carry the rooms; the sky only fills what they leave */ let last = 0, slow = 0, frames = 0, sd = 0;
function tick(dt) {
  gamepad(dt); if (S.fpv) me.yaw += ((keys.ArrowRight ? 1 : 0) - (keys.ArrowLeft ? 1 : 0)) * dt * 1.9; if (S.mode == 'walk') walk(dt); else { orbit.update(); if (camera.position.y < .6) camera.position.y = .6; }
  const want = S.doors ? 1 : 0; if (doorT != want) { doorT += Math.sign(want - doorT) * Math.min(Math.abs(want - doorT), dt * .28); if (doorT == want || (sd += dt) > .25) { sun.shadow.needsUpdate = true; sd = 0; } } const e = doorT * doorT * (3 - 2 * doorT); for (const d of P.hall.doors) d.position.z = d.userData.s * e * 31;
  sunFocus();
  { const o = S.mode == 'orbit' && Math.abs(camera.position.z) > 27.5, s = Math.sign(camera.position.z); hallPlane.normal.set(0, 0, -s); hallPlane.constant = o ? 26.2 : 999; }
  for (const p of P.pods.props) { p.userData.w = (p.userData.w || 0) + ((S.run ? 14 : 0) - (p.userData.w || 0)) * Math.min(1, dt * .8); p.rotation.x += p.userData.w * dt; }
  { P.decks.moveDoors(S.mode == 'walk' ? me.p : null, dt); for (const o of luiks) { const up = (S.mode != 'walk' ? o.id == 1 : climb?.luik == o.id || o.near(me.p)) ? 1 : 0; if (o.t != up) { o.t += Math.sign(up - o.t) * Math.min(Math.abs(up - o.t), dt * 2.4); o.set(o.t); sun.shadow.needsUpdate = true; } } }
  if (S.layer == 'cut') { const s = camera.position.z < -4 ? -1 : camera.position.z > 4 ? 1 : cutSide; if (s != cutSide) { cutSide = s; plane.normal.set(0, 0, -s); setLayer('cut'); } }
  const inside = S.mode == 'walk' && me.p.y > .3; if ((lt += dt) > .22) { lt = 0; relight(); drawStrip(); const d = camera.position.distanceTo(new THREE.Vector3(190, 6, 0)); P.decks.F.visible = P.props.visible = d < 90 || S.layer != 'skin' || inside; }
  if ((tipT += dt) > .09) { tipT = 0; const q = S.mode == 'walk' && !climb && (S.fpv || aim.on) && $('#list').hidden ? (camera.updateMatrixWorld(), aim.r.setFromCamera(S.fpv ? aim.o : aim.p, camera), tipAt(aim.r.ray.origin, aim.r.ray.direction, 3)) : null, el = $('#tip'); if ((q && q.q) != aim.q) { aim.q = q && q.q; el.hidden = !q; if (q) { el.firstChild.textContent = q.n; el.lastChild.textContent = q.t; } } if (q && !S.fpv) { const w = el.offsetWidth, h = el.offsetHeight; el.style.left = Math.max(10, Math.min(innerWidth - w - 10, aim.x + 18)) + 'px'; el.style.top = (aim.y + h + 30 > innerHeight ? aim.y - h - 14 : aim.y + 18) + 'px'; } else if (q) el.style.left = el.style.top = ''; }
  for (const l of pool) { const n = l.userData.l, t = n ? n.i * (n.d > 20 ? (S.night ? 1 : .0) : LAMP) : 0; l.intensity += (t - l.intensity) * Math.min(1, dt * 7); }
  hemi.intensity += ((S.night ? .24 : (inside ? (me.p.y < 3.2 && me.p.x > 199 ? .4 : .11) : .32) * dayK) - hemi.intensity) * Math.min(1, dt * 4); scene.environmentIntensity += ((S.night ? (inside ? .5 : 1.3) : (inside ? (me.p.y < 3.2 && me.p.x > 199 ? .6 : .25) : .52) * (.35 + .65 * dayK)) - scene.environmentIntensity) * Math.min(1, dt * 4);
  { const c = camera.position, o = S.mode == 'orbit' && (c.x > 256 || Math.abs(c.z) > 28 || c.x < -12 || c.y > 50); for (const d of P.hall.doors) d.visible = !o; P.hall.HB.visible = true; }
}
function loop(t) { requestAnimationFrame(loop); const dt = Math.min(.05, (t - last) / 1000 || 0), real = t - last; last = t; if (document.hidden) return; tick(dt); draw();
  if (++frames > 90) { slow = slow * .95 + (real > 30 ? 1 : 0) * .05; if (slow > .6 && dpr > .85) { dpr = Math.max(.85, dpr * .85); renderer.setPixelRatio(dpr); renderer.setSize(innerWidth, innerHeight, false); slow = 0; frames = 0; } else if (slow > .6 && fx) { fx = false; slow = 0; frames = 0; } } }
(async () => {
  try {
    const t0 = performance.now(), wl = loadWalk(); await build(); await wl; post = makePost(renderer, touch);
    sun.castShadow = true; sun.shadow.autoUpdate = false; sun.shadow.mapSize.set(touch ? 2048 : 4096, touch ? 2048 : 4096); sun.shadow.radius = 1.6;
    setHour(S.hour); setDoors(S.doors, true); setRun(S.run); setStyle(S.warm); if (!TEST) S.layer = 'skin'; setLayer(S.layer); addEventListener('resize', resize); await document.fonts.ready.catch(() => { }); resize(); jump(S.place); relight();
    window.__pods = PODS; window.__h = { baked, HATCH, HATCH2, HOLES, luiks, rooms: ROOMS, tipAt, TIPS, aim, settle, keelY, enter, leave, hop, PDOOR, THREE, scene, camera, renderer, orbit, me, S, P, jump, setLayer, setHour, sunFocus, sun, setDoors, setStyle, tick, floors, solids, links, floorAt, hits, get link() { return link; }, take, get climb() { return climb; }, tryMove, PLACES, relight, pool, setMode, keys, lamps, ms: performance.now() - t0, frame: (n = 40) => { for (let i = 0; i < n; i++) tick(.05); draw(); } };
    if (!TEST) { draw(); requestAnimationFrame(loop); } const l = $('#load'); l.style.opacity = 0; setTimeout(() => l.remove(), TEST ? 0 : 750); document.body.dataset.ready = 1;
  } catch (e) { console.error(e); $('#loadT').textContent = 'The 3D view could not start here: ' + e.message; }
})();
