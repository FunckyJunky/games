// kantoor.js: the secretary's office, laid over the simple app (public/other/praat/index.html, opened with ?kantoor). The page keeps doing all the
// work: listening, asking Claude, messages, settings. This only shows it and passes taps on. It reads the page's own variables:
/* global S, R, conv:writable, idle:writable, since:writable, busy, speaking, problem:writable, known, share, ctx, player, light, listen, end, hush, wake, unread, tellNote, draw, save, bell, canBell, $ */
import * as T from 'three';
import { createStyle } from './kit/webgl.js';
import { keyLight } from './kit/light.js';
import { pickQuality } from './kit/recipe.js';
import { build } from './scene.js';
import { looks } from './looks.js';

const HOME = '/other/praat/kantoor/', PAPER = { potlood: '#e9e6dd', noir: '#a9a396', riso: '#f8f1e2' };
const W = {
  nl: { del: 'Verwijderen', look: 'Tekenstijl', potlood: 'Potlood', noir: 'Film noir', riso: 'Drukwerk', read: 'Gesprek lezen en typen', back: 'Terug naar het bureau', menu: 'Menu', photo: 'Foto van een brief maken', talk: 'Praten', doc: 'Document' },
  uk: { del: 'Видалити', look: 'Стиль малюнка', potlood: 'Олівець', noir: 'Нуар', riso: 'Друк', read: 'Читати розмову й писати', back: 'Назад до столу', menu: 'Меню', photo: 'Сфотографувати лист', talk: 'Говорити', doc: 'Документ' },
  en: { del: 'Delete', look: 'Drawing style', potlood: 'Pencil', noir: 'Film noir', riso: 'Print', read: 'Read the talk and type', back: 'Back to the desk', menu: 'Menu', photo: 'Take a photo of a letter', talk: 'Talk', doc: 'Document' },
};
const w = (k) => W[S.lang][k], make = (tag, props, to) => { const e = Object.assign(document.createElement(tag), props); to?.append(e); return e; };
document.head.append(make('style', { textContent: `
body.kantoor>header,body.kantoor>main,body.kantoor>footer{display:none}
#bureau{position:fixed;inset:0;width:100%;height:100%;display:none;touch-action:none;-webkit-tap-highlight-color:transparent}body.kantoor #bureau{display:block}
#hamb{position:fixed;z-index:3;left:calc(6px + env(safe-area-inset-left));top:calc(6px + env(safe-area-inset-top));width:48px;height:48px;min-height:0;padding:0;background:none;display:none;place-items:center}body.kantoor #hamb{display:grid}
#hamb svg{width:24px;height:24px;stroke:#1b1620;stroke-width:2.6;filter:drop-shadow(0 0 1px #fffaf0) drop-shadow(0 0 2px #fffaf0) drop-shadow(0 0 3px #fffaf0)}
#briefje{position:fixed;z-index:4;left:50%;top:50%;width:min(300px,78vw);padding:26px 22px 34px;background:#f0d666;color:#1b1620;font-size:1em;line-height:1.35;font-weight:600;border-radius:2px;text-align:left;transform:translate(-50%,-50%) rotate(-2.5deg);box-shadow:0 14px 34px #0007;display:none}body.kantoor #briefje.op{display:block}
#vast{border:0;padding:0;background:none;max-width:none;max-height:none;width:100%;height:100%;overflow:hidden}#vast[open]{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:22px}#vast::backdrop{background:#141013d9}
#vast img{max-width:88vw;max-height:72dvh;transform:rotate(-1.2deg);box-shadow:0 18px 50px #000a;background:#fff}
#vast button{background:#fffaf0;color:#1b1620;min-width:230px;min-height:64px}
.stijl{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}.stijl button{padding:8px 4px;font-size:min(.86em,20px)}.stijl [aria-pressed=true]{background:var(--main);color:var(--on)}
.sr{position:fixed;width:1px;height:1px;min-height:0;padding:0;overflow:hidden;clip-path:inset(50%)}body:not(.kantoor) .sr{display:none}
@media(prefers-reduced-motion:no-preference){#vast[open] img{animation:pak .28s cubic-bezier(.2,.9,.3,1)}@keyframes pak{from{transform:translateY(40vh) scale(.35) rotate(9deg)}}}` }));
const canvas = make('canvas', { id: 'bureau' }, document.body), hamb = make('button', { id: 'hamb', type: 'button', innerHTML: '<svg viewBox="0 0 24 24"><path d="M4 7h16M4 12h16M4 17h16"/></svg>' }, document.body);
canvas.setAttribute('aria-hidden', 'true'); const slip = make('button', { id: 'briefje', type: 'button' }, document.body); slip.setAttribute('role', 'status');
const srTalk = make('button', { className: 'sr' }, document.body), srPhoto = make('button', { className: 'sr' }, document.body), srDocs = make('div', {}, document.body);

// ---------- the menu: the settings that were there already, with the style and the written talk on top
hamb.onclick = () => $('gear').onclick(); const form = $('set').querySelector('form'), styleL = make('div', { style: 'display:grid;gap:6px;font-weight:600' }), styleT = make('span', {}, styleL), row = make('div', { className: 'stijl' }, styleL), read = make('button', { type: 'button', className: 'sec' });
form.prepend(styleL, read); const pick = {}; for (const k of Object.keys(looks)) { pick[k] = make('button', { type: 'button', className: 'sec' }, row); pick[k].onclick = () => { S.look = k; save(); label(); $('set').close(); start(); }; }
read.onclick = () => { document.body.classList.toggle('kantoor'); $('set').close(); label(); if (document.body.classList.contains('kantoor')) { size(); wants = true; } };
function label() { styleT.textContent = w('look'); for (const k in pick) { pick[k].textContent = w(k); pick[k].setAttribute('aria-pressed', String(k === look())); } read.textContent = w(document.body.classList.contains('kantoor') ? 'read' : 'back'); hamb.setAttribute('aria-label', w('menu')); srTalk.textContent = w('talk'); srPhoto.textContent = w('photo'); throwAway.textContent = w('del'); document.documentElement.style.background = PAPER[look()]; }
const look = () => (looks[S.look] ? S.look : 'potlood');

// ---------- the documents: they stay on this phone, on her desk
const box = new Promise((ok) => { try { const q = indexedDB.open('praat-bureau', 1); q.onupgradeneeded = () => q.result.createObjectStore('docs', { keyPath: 'id', autoIncrement: true }); q.onsuccess = () => ok(q.result); q.onerror = () => ok(null); } catch (e) { ok(null); } });
const store = async (mode, f) => { const d = await box; if (!d) return null; return new Promise((ok) => { const q = f(d.transaction('docs', mode).objectStore('docs')); q.onsuccess = () => ok(q.result); q.onerror = () => ok(null); }); };
let docs = [], count = 0; const MOST = 30;
const place = (n) => { const P = [[-1.65, 2.45, .2], [1.75, 2.75, -.16], [-1.0, 3.75, .08], [1.25, 3.95, .12], [-2.1, 3.4, -.2], [2.1, 3.5, .22], [.1, 4.15, -.05]], p = P[n % P.length], k = Math.sin(n * 91.7) * .5; return { x: p[0] + k * .3, z: p[1] + k * .25, r: p[2] + k * .3, y: .40 + n * .035 }; };
async function lay(d, fall) {
  const i = new Image(); i.src = 'data:image/jpeg;base64,' + d.jpg; try { await i.decode(); } catch (e) { return; } if (!O) return;
  const p = place(d.n), m = O.doc(i); m.position.set(p.x, p.y, p.z); m.rotation.z = p.r; m.userData.doc = d; d.mesh = m; if (fall) d.fall = { t: 0, p };
}
const numbered = () => { srDocs.replaceChildren(...docs.map((d, i) => { const b = make('button', { className: 'sr', textContent: w('doc') + ' ' + (i + 1) }); b.onclick = () => take(d); return b; })); };
window.scanned = async (jpg) => {                              // the page calls this with every new photo
  const d = { jpg, at: Date.now() }; d.id = await store('readwrite', (s) => s.add({ jpg, at: d.at })); d.n = count++; docs.push(d); if (docs.length > MOST) away(docs[0]);
  numbered(); await lay(d, true); conv = true; idle = 0; since = S.after; light();   // and the talk goes on after her answer
};
function away(d) { docs = docs.filter((x) => x !== d); if (d.mesh) { d.mesh.removeFromParent(); d.mesh.geometry.dispose(); d.mesh.material.map?.dispose(); } if (d.id != null) store('readwrite', (s) => s.delete(d.id)); for (const m of S.chat) if (m.jpg === d.jpg) delete m.jpg; numbered(); }
const vast = make('dialog', { id: 'vast' }, document.body), big = make('img', { alt: '' }, vast), throwAway = make('button', { type: 'button' }, vast); let held = null;
function take(d) { held = d; big.src = 'data:image/jpeg;base64,' + d.jpg; if (d.mesh) d.mesh.visible = false; vast.showModal(); }
vast.onclose = () => { if (held?.mesh) held.mesh.visible = true; held = null; };
vast.onclick = (e) => { if (e.target !== throwAway) vast.close(); }; throwAway.onclick = () => { const d = held; vast.close(); if (d) away(d); };

// ---------- the microphone starts with the app. A browser that wants a tap first gets one; then she sleeps until she is touched
let wants = true, trying = 0;
const free = () => !conv && !busy && !document.hidden && !document.querySelector('dialog[open]') && document.body.classList.contains('kantoor');
async function begin() {
  if (!free()) return; wants = false; problem = null; conv = true; idle = 0; since = S.after; light(); listen(); const me = ++trying;
  for (let i = 0; i < 80 && me === trying && conv; i++) { await new Promise((ok) => setTimeout(ok, 250)); if (R?.stream) { if (ctx && ctx.state !== 'running') { await new Promise((ok) => setTimeout(ok, 700)); if (ctx && ctx.state !== 'running') end(); } return; } }
}
setInterval(() => { if (wants && known && share !== null && free()) begin(); }, 400);
document.addEventListener('visibilitychange', () => { if (document.hidden) trying++; else { wants = true; tick = 0; } });
addEventListener('pageshow', () => { wants = true; });
function full() { const e = document.documentElement; if (!document.fullscreenElement && e.requestFullscreen && matchMedia('(pointer:coarse)').matches && !matchMedia('(display-mode:standalone)').matches && !navigator.standalone) e.requestFullscreen({ navigationUI: 'hide' }).catch(() => {}); }
const photo = () => { if (busy) return; $('photo').onclick(); }, talk = () => { if (!conv && !busy) { wake(); begin(); } else $('talk').onclick(); };
srTalk.onclick = talk; srPhoto.onclick = photo; $('file').setAttribute('capture', 'environment');
function letter() { const m = unread(); if (!m || busy) return; hush(); wake(); if (canBell && Notification.permission === 'default') bell(true); if (!conv) { conv = true; idle = 0; since = S.after; light(); } tellNote(m); }
const ray = new T.Raycaster(); let down = null;
canvas.onpointerdown = (e) => { down = [e.clientX, e.clientY]; };
canvas.onclick = (e) => {                                       // click, not pointerup: that click would land on the picture that has just opened
  if (!down || Math.hypot(e.clientX - down[0], e.clientY - down[1]) > 14 || !O) return; down = null;
  ray.setFromCamera(new T.Vector2(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2), O.camera); let hit = ray.intersectObjects(O.scene.children, true).filter((h) => visible(h.object))[0]?.object, d = hit?.userData.doc;
  // the phone is what matters most: a tap close to it counts as well
  const at = O.phone.position.clone().project(O.camera), near = Math.hypot((at.x + 1) / 2 * innerWidth - e.clientX, (1 - at.y) / 2 * innerHeight - e.clientY) < 34;
  for (let o = hit; o; o = o.parent) { if (o === O.phone) return photo(); if (o === O.news) return letter(); }
  if (d) return take(d); if (near) return photo(); full(); talk();
};
const visible = (o) => { for (; o; o = o.parent) if (!o.visible) return false; return true; };
slip.onclick = () => { problem = null; draw(); wants = true; };

// ---------- the scene
let O = null, style = null, renderer = null, move = null, model = null, tick = 0, minute = -1;
const files = Promise.all([fetch(HOME + 'model.json?2').then((r) => r.json()), fetch(HOME + 'kantoor.bin?2').then((r) => r.arrayBuffer())]);
const sm = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); };
/** her jaw and her fingers: which points of the sculpture go along, and how far */
function joints(o) {
  const hg = o.P.head.attributes.position, h0 = hg.array.slice(), jaw = [], fg = o.P.hand.attributes.position, f0 = fg.array.slice(), fin = [[], [], [], []], H = model[0].hand;
  for (let i = 0; i < hg.count; i++) { const x = Math.abs(h0[i * 3]), y = h0[i * 3 + 1], z = h0[i * 3 + 2], l = -.682 - 1.15 * x * x, b = .012 + .5 * sm(.2, .6, x), k = sm(l + b * .5, l - b * .5, y) * sm(-.35, .45, z); if (k > .01) jaw.push(i, k); }
  for (let i = 0; i < fg.count; i++) { const x = f0[i * 3] - H.o[0], z = f0[i * 3 + 2] - H.o[2], a = x * H.along[0] + z * H.along[2], s = x * H.side[0] + z * H.side[2]; if (a < .2 || s > .53) continue; for (let k = 0; k < 4; k++) { const d = Math.exp(-(((s - H.lanes[k]) / .11) ** 2)) * sm(.25, .9, a); if (d > .05) fin[k].push(i, d); } }
  return { jaw(v) { for (let j = 0; j < jaw.length; j += 2) { const i = jaw[j] * 3, k = jaw[j + 1] * v; hg.array[i + 1] = h0[i + 1] - k * .17; hg.array[i + 2] = h0[i + 2] - k * .05; } hg.needsUpdate = true; },
    fingers(v) { const a = fg.array; for (const f of fin) for (let j = 0; j < f.length; j += 2) a[f[j] * 3 + 1] = f0[f[j] * 3 + 1]; fin.forEach((f, n) => { for (let j = 0; j < f.length; j += 2) a[f[j] * 3 + 1] += f[j + 1] * v[n] * .2; }); fg.needsUpdate = true; } };
}
function size() {
  if (!O) return; const a = innerWidth / innerHeight; renderer.setPixelRatio(Math.min(devicePixelRatio || 1, 2)); renderer.setSize(innerWidth, innerHeight, false);
  O.camera.aspect = a; O.camera.fov = 2 * Math.atan(Math.tan(Math.PI / 12) * Math.max(1, .565 / a)) * 180 / Math.PI; O.camera.updateProjectionMatrix(); style?.resize();
}
addEventListener('resize', size);
async function start() {
  model ||= await files; const L = looks[look()]; renderer ||= new T.WebGLRenderer({ canvas, antialias: false, powerPreference: 'low-power' });
  if (style) { style.dispose(); O.scene.traverse((o) => { o.geometry?.dispose(); for (const m of [o.material].flat()) { m?.map?.dispose(); m?.dispose(); } }); }
  O = build(...model, L.tone); size(); L.before(O); keyLight({ renderer, scene: O.scene, camera: O.camera, from: L.from || [.7, .75, .75], intensity: 3, mapSize: 1024 });
  style = createStyle({ renderer, scene: O.scene, camera: O.camera, recipe: L.recipe, quality: pickQuality() === 'low' ? 'low' : 'auto' }); size(); move = joints(O); minute = -1; label();
  for (const d of docs) { d.mesh = null; d.fall = null; await lay(d); }
}
// what she does. Everything glides towards where it should be; the picture itself is drawn twelve times a second, like a drawn film
const now = { lid: 1, gx: 0, gy: 0, brow: 0, yaw: 0, pitch: 0, jaw: 0, nod: 0, sigh: 0 }, still = matchMedia('(prefers-reduced-motion:reduce)').matches;
let blinkAt = 2, lookAt = 0, glance = [0, 0], drumAt = 6, sighAt = 9, last = 0;
function act(t, dt) {
  const mode = speaking ? 'speak' : busy ? 'think' : conv ? 'listen' : 'sleep', hears = mode === 'listen' && R && R.heard > .15 && R.quiet < .8;
  if (t > lookAt) { lookAt = t + 1.6 + Math.random() * 3.4; const r = Math.random(); glance = mode === 'listen' && !hears ? (r < .3 ? [.40, -.20] : r < .5 ? [-.05, .40] : r < .62 ? [-.4, .1] : [0, 0]) : [0, 0]; }   // the clock, her nails, the pile
  if (mode === 'think') glance = [-.22 + .1 * Math.sin(t * .7), -.26]; if (mode === 'speak' && Math.sin(t * .45) > .93) glance = [.1, -.32];           // she rolls her eyes now and then
  if (t > sighAt) { sighAt = t + 14 + Math.random() * 16; if (mode === 'listen' && !hears) now.sigh = 1; }
  now.sigh = Math.max(0, now.sigh - dt / 2.6); const sigh = Math.sin(now.sigh * Math.PI);
  const to = { lid: { speak: -.14, think: -.10, listen: hears ? -.30 : -.10, sleep: .80 }[mode] + sigh * .35, gx: glance[0], gy: glance[1], brow: hears ? .05 : mode === 'think' ? .035 : mode === 'sleep' ? -.02 : 0, yaw: glance[0] * .16, pitch: mode === 'sleep' ? .10 : glance[1] * .1 + sigh * .05, nod: 0, jaw: 0 };
  if (mode === 'speak' && (player.paused === false || (window.speechSynthesis && speechSynthesis.speaking))) to.jaw = Math.max(0, .42 + .5 * Math.sin(t * 13.1) * Math.sin(t * 5.3 + 1) + .22 * Math.sin(t * 21)); else to.jaw = sigh * .3 + (mode === 'sleep' ? .10 : 0);
  for (const k in to) now[k] += (to[k] - now[k]) * (1 - Math.exp(-dt * (k === 'jaw' ? 26 : k === 'gx' || k === 'gy' ? 16 : 5)));
  let lid = now.lid; if (t > blinkAt) { lid = .8; if (t > blinkAt + .1) blinkAt = t + 1.8 + Math.random() * 4; }
  for (const e of O.eyes) { e.up.rotation.x = .22 + Math.max(-.46, lid + (lid < .5 ? now.gy * .9 : 0)); e.ball.rotation.set(now.gy, now.gx, 0); e.brow.position.y = now.brow; }
  const calm = still ? 0 : 1, breath = Math.sin(t * (mode === 'sleep' ? 1.1 : 1.7)) * calm; O.head.rotation.set(.06 + now.pitch + .008 * breath, .10 + now.yaw, .20 + .012 * Math.sin(t * .6) * calm + (mode === 'speak' ? .012 * Math.sin(t * 3.1) : 0)); O.head.position.y = 4.86 + .018 * breath - sigh * .05;
  O.she.scale.y = 1 + .0025 * breath + sigh * .006; move.jaw(now.jaw); O.say(now.jaw);
  if (t > drumAt + 2.4) drumAt = t + 5 + Math.random() * 9; const beat = mode === 'think' || (mode === 'listen' && !hears && t > drumAt); move.fingers([0, 1, 2, 3].map((i) => (beat ? Math.max(0, Math.sin(t * 9 - i * .75)) ** 2 : 0)));
  // the desk: the phone glows, a closed letter from the family, sheets that come down
  O.glow.intensity = O.glow.userData.i ??= O.glow.intensity; O.news.visible = !!unread(); if (O.news.visible) O.news.position.y = .50 + Math.max(0, Math.sin(t * 2.2)) ** 6 * .16 * calm;
  for (const d of docs) if (d.fall && d.mesh) { const f = d.fall; f.t = Math.min(1, f.t + dt / .75); const e = 1 - (1 - f.t) ** 3; d.mesh.position.set(f.p.x * e, f.p.y + (1 - e) * 7, f.p.z + (1 - e) * 4); d.mesh.rotation.set(-Math.PI / 2 + (1 - e) * .9, 0, f.p.r + (1 - e) * 1.5); if (f.t >= 1) d.fall = null; }
  const c = new Date(); if (c.getMinutes() !== minute) { minute = c.getMinutes(); O.clock.draw(c.getHours(), minute); }
}
function frame(ms) {
  requestAnimationFrame(frame); if (!O || !style || !move || !document.body.classList.contains('kantoor')) return;
  const asleep = !conv && !busy && !speaking && !docs.some((d) => d.fall); if (ms - tick < (asleep ? 160 : 80)) return; const dt = Math.min(.25, (ms - (last || ms)) / 1000); last = tick = ms;
  const text = problem ? $('log').querySelector('.err')?.textContent || '' : ''; if (slip.textContent !== text) slip.textContent = text; slip.classList.toggle('op', !!text);
  act(ms / 1000, dt); style.render(); window.kantoorKlaar = true;
}
(async () => { label(); const all = await store('readonly', (s) => s.getAll()); docs = (all || []).map((d) => ({ ...d, n: count++ })); numbered(); try { await start(); } catch (e) { console.error(e); window.kantoorFout = String(e && e.message || e); document.title = 'Claude (' + window.kantoorFout.slice(0, 80) + ')'; document.body.classList.remove('kantoor'); window.scanned = null; $('file').removeAttribute('capture'); trying++; wants = false; if (conv) end(); styleL.remove(); read.remove(); } requestAnimationFrame(frame); })();
window.kantoorPlek = () => { const m = docs.at(-1)?.mesh; if (!m) return null; const v = m.position.clone().project(O.camera); return [(v.x + 1) / 2 * innerWidth, (1 - v.y) / 2 * innerHeight].map(Math.round); };   // for the test: where the newest document lies
