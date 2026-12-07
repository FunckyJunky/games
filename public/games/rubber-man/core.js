'use strict';
/* =====================================================================
   CORE: canvas, loop, input (touch, mouse, keys, gamepad), scenes,
   dialogue (spoken), menus, saving, and the script API the story uses.
   ===================================================================== */
const $ = s => document.querySelector(s);
const $$ = s => Array.from(document.querySelectorAll(s));
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const sleep = ms => new Promise(r => setTimeout(r, ms));
const esc = s => String(s).replace(/[&<>"]/g, ch => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[ch]));

/* ---------- state ---------- */
let F = {};                                   // story flags of this run
const ST = { names: [], items: [], ch: 'pro' };
const PROPS = {};                             // scene switches for cutscenes
let SAVE = loadSave();
let paused = false, busy = 0, mode = 'title'; // title | play | catch | chase | end
let talkingNow = null;
let T = 0;

function loadSave() {
  try { const s = JSON.parse(localStorage.getItem('rubberman.v1') || 'null'); if (s) return Object.assign({ chapters: {}, cards: [], endings: [], settings: {} }, s); } catch (e) {}
  return { run: null, chapters: {}, cards: [], endings: [], settings: {} };
}
function persist() { try { localStorage.setItem('rubberman.v1', JSON.stringify(SAVE)); } catch (e) {} }
const SET = Object.assign({ voice: true, rate: 1, jackVoice: '', auto: true, music: 0.7, sfx: 0.9, fx: true, text: 'm' }, SAVE.settings);
function applySettings() {
  TTS.on = SET.voice; TTS.rate = SET.rate; TTS.jackVoice = SET.jackVoice;
  AU.vol.music = SET.music; AU.vol.sfx = SET.sfx; AU.setVolumes();
  document.body.dataset.text = SET.text;
  SAVE.settings = SET; persist();
}

const hasName = id => ST.names.includes(id);
const hasItem = id => ST.items.includes(id);
function item(id) { if (!hasItem(id)) ST.items.push(id); updateHud(); }

/* ---------- canvas & layout ---------- */
const cv = $('#cv'), ctx = cv.getContext('2d');
let VW = 960, VH = 540, SC = 1, DPR = 1, portraitMode = false;
const LC = document.createElement('canvas'), lc = LC.getContext('2d');      // light/darkness layer
const VG = document.createElement('canvas'), vg = VG.getContext('2d');      // vignette
const GRAIN = [];
function layout() {
  const w = window.innerWidth, h = window.innerHeight;
  DPR = Math.min(window.devicePixelRatio || 1, 2);
  portraitMode = w < h * 0.95;
  document.body.classList.toggle('portrait', portraitMode);
  let bw, bh;
  if (portraitMode) { VW = 600; bw = w; bh = Math.round(w * VH / VW); }
  else { bw = w; bh = h; VW = clamp(Math.round(VH * w / h), 760, 1300); }
  cv.style.width = bw + 'px'; cv.style.height = bh + 'px';
  document.documentElement.style.setProperty('--cvh', bh + 'px');
  cv.width = Math.round(bw * DPR); cv.height = Math.round(bh * DPR);
  SC = cv.height / VH;
  LC.width = Math.round(VW / 2); LC.height = Math.round((VH + EXTRA) / 2);
  VG.width = VW; VG.height = VH;
  const g = vg.createRadialGradient(VW / 2, VH / 2, VH * 0.35, VW / 2, VH / 2, VW * 0.72);
  g.addColorStop(0, 'rgba(0,0,0,0)'); g.addColorStop(1, 'rgba(0,0,0,0.78)');
  vg.clearRect(0, 0, VW, VH); vg.fillStyle = g; vg.fillRect(0, 0, VW, VH);
  if (scene) prerender();
}
function makeGrain() {
  for (let k = 0; k < 3; k++) {
    const g = document.createElement('canvas'); g.width = g.height = 192; const x = g.getContext('2d'), d = x.createImageData(192, 192);
    for (let i = 0; i < d.data.length; i += 4) { const v = Math.random() * 255; d.data[i] = d.data[i + 1] = d.data[i + 2] = v; d.data[i + 3] = Math.random() < 0.5 ? 40 : 0; }
    x.putImageData(d, 0, 0); GRAIN.push(ctx.createPattern(g, 'repeat'));
  }
}

/* ---------- scene ---------- */
let scene = null, bgC = null, farC = null, bgS = 1, cam = 0, camT = 0, camY = 0, camFocus = null;
function focus(x) { camFocus = x; }
const EXTRA = 80;
const jack = { x: 300, face: 1, walk: 0, moving: false, target: null, hot: null, speed: 170, hidden: false, stun: 0, visible: true };
let actors = {};
const ghostProg = {};
function L() { return scene.L; }
function prerender() {
  const A = scene.A, w = scene.w;
  bgS = Math.min(SC, 2, 8000 / w);
  bgC = document.createElement('canvas'); bgC.width = Math.ceil(w * bgS); bgC.height = Math.ceil((VH + EXTRA) * bgS);
  const c = bgC.getContext('2d'); c.scale(bgS, bgS); c.lineJoin = 'round'; c.lineCap = 'round';
  BOIL = 0; c.fillStyle = '#000'; c.fillRect(0, 0, w, VH + EXTRA);
  A.bg(c, w, VH);
  c.drawImage(bgC, 0, (VH - 46) * bgS, bgC.width, 46 * bgS, 0, VH, w, EXTRA);
  if (!A.white && !A.day) { c.fillStyle = 'rgba(0,0,0,0.35)'; c.fillRect(0, VH, w, EXTRA); }
  farC = null;
  if (A.far) {
    const fw = scene.farW = Math.ceil(Math.max(0, w - 760) * 0.35 + 1340); farC = document.createElement('canvas'); farC.width = Math.ceil(fw * bgS); farC.height = Math.ceil(VH * bgS);
    const f = farC.getContext('2d'); f.scale(bgS, bgS); A.far(f, fw, VH);
  }
}
function loadScene(id, x, face, opts = {}) {
  camFocus = null;
  const Lg = LOGIC[id], A = (opts.white && SCENE_ART[id + '_white']) || SCENE_ART[id];
  scene = { id, L: Lg, A, w: Lg.w, ground: Lg.ground, opts };
  prerender();
  actors = {};
  (Lg.actors || []).forEach(d => { const k = d.tag || d.id; actors[k] = { key: k, id: d.id, def: d, x: d.x, face: d.face || 1, target: null, speed: 120, walk: 0, moving: false, k: 1, seed: Math.random() * 9 }; });
  jack.x = x != null ? x : jack.x; jack.face = face || 1; jack.target = null; jack.hot = null; jack.moving = false; jack.hidden = false; jack.visible = true;
  for (const k in ghostProg) delete ghostProg[k];
  cam = camT = clamp(jack.x - VW / 2, 0, Math.max(0, scene.w - VW));
  if (Lg.music) AU.setMood(Lg.music);
  AU.setRain(Lg.rain || 0, Lg.indoor); rainK = Lg.indoor ? 0 : (Lg.rain || 0);
  AU.setCrowd(id === 'square' ? 1 : 0);
  AU.fireOn = !!(Lg.fire || PROPS.fire);
  scareTimer = 30 + Math.random() * 40;
}

/* ---------- transitions ---------- */
const FX = { iris: 1, irisT: 1, whiteK: 0, whiteT: 0, flashK: 0, flashC: '#fff', shakeA: 0, shakeT: 0, scareK: 0, blackK: 0 };
function tween(key, to, sec) {
  return new Promise(res => { const from = FX[key], t0 = performance.now(); const step = () => { const k = Math.min(1, (performance.now() - t0) / (sec * 1000)); FX[key] = from + (to - from) * (k * k * (3 - 2 * k)); k < 1 ? requestAnimationFrame(step) : res(); }; step(); });
}
async function goScene(id, x, face, opts = {}) {
  const white = FX.whiteK > 0.5;
  if (scene && !white) { AU.sfx('iris'); await tween('iris', 0, 0.45); }
  loadScene(id, x, face, opts);
  if (white) { FX.iris = 1; await tween('whiteK', 0, 1.2); }
  else { await sleep(120); await tween('iris', 1, 0.5); }
  if (scene.L.enter) await scene.L.enter();
}
async function fadeWhite() { music('none'); await tween('whiteK', 1, 1.4); await sleep(500); }
function flash(col = '#fff', k = 0.5) { FX.flashC = col; FX.flashK = k; }
function shake(a, sec) { FX.shakeA = a; FX.shakeT = sec; }
async function scare(k = 1) { AU.sfx('sting'); FX.scareK = k; shake(10 * k, 0.5); await sleep(650); }

/* ---------- script API ---------- */
async function runScript(fn) {
  busy++; jack.target = null; jack.hot = null;
  try { await fn(); } catch (e) { console.error(e); }
  finally { busy = Math.max(0, busy - 1); }
}
async function wait(ms) { let t = 0; while (t < ms) { await sleep(40); if (!paused) t += 40; } }
function music(m) { AU.setMood(m); }
function sfx(id, o) { AU.sfx(id, o); }
function rainLevel(v) { rainK = v; AU.setRain(v, scene && scene.L.indoor); }
function setActor(id, p) {
  let a = actors[id];
  if (!a) a = actors[id] = { key: id, id, def: { id }, x: 0, face: 1, target: null, speed: 120, walk: 0, moving: false, k: 1, seed: Math.random() * 9 };
  Object.assign(a, p);
}
function walkTo(id, x) {
  const a = id === 'jack' ? jack : actors[id];
  if (!a) return Promise.resolve();
  a.target = x; a.face = x > a.x ? 1 : -1;
  return new Promise(res => { a._arrive = res; });
}
const N = (t, o) => say('n', t, o);
const J = (t, o) => say('jack', t, o);

/* ---------- dialogue ---------- */
const D = { on: false, who: null, text: '', shown: 0, t0: 0, bIdx: -1, started: 0, spoken: false, ok: true, resolve: null, opts: {}, lastShown: -1, doneAt: 0 };
const dlg = $('#dlg'), dlgTxt = $('#dlg .txt'), dlgWho = $('#dlg .who'), pcv = $('#portrait'), pctx = pcv.getContext('2d');
function say(who, text, opts = {}) {
  return new Promise(resolve => {
    D.on = true; D.who = who; D.text = text; D.opts = opts; D.shown = 0; D.lastShown = -1; D.bIdx = -1; D.started = 0; D.spoken = false; D.ok = true; D.doneAt = 0; D.resolve = resolve; D.t0 = performance.now();
    const ch = CHARS[who] || CHARS.n;
    dlg.className = 'show' + (opts.nameCard ? ' nm' : '') + (who === 'n' ? ' narr' : '') + (opts.written ? ' written' : '') + (opts.radio ? ' radio' : '') + (who === 'record' ? ' narr' : '') + (who === 'rubber' ? ' rubber' : '');
    dlgWho.textContent = who === 'n' ? '' : (opts.radio && who !== 'radio' ? ch.name + ' · RECORDING' : opts.written ? ch.name + ' · IN WRITING' : ch.name);
    const hasP = who !== 'n' && who !== 'record' && !opts.written;
    pcv.style.display = hasP ? 'block' : 'none';
    if (hasP) drawPortrait(pctx, who === 'radio' ? 'radio' : (opts.radio && who === 'felix' ? 'radio' : who), T, true);
    talkingNow = (who === 'n' || who === 'record') ? null : who;
    renderLine();
    AU.setDuck(0.45);
    const rate = TTS.cfg(who).rate;
    D.cps = 14.5 * rate;
    TTS.speak(text, who, opts, (idx, start) => { if (start && !D.started) D.started = performance.now(); if (!start) D.bIdx = Math.max(D.bIdx, idx); })
      .then(ok => { if (D.resolve !== resolve) return; D.spoken = true; D.ok = ok; if (!ok) { D.started = 0; D.t0 = performance.now() - D.shown / 40 * 1000; } else { D.shown = text.length; } D.doneAt = performance.now(); if (talkingNow === who) talkingNow = null; });
  });
}
function renderLine() {
  if (D.shown === D.lastShown) return;
  D.lastShown = D.shown;
  const n = Math.round(D.shown), t = D.text;
  const vis = window.CY ? CY.corrupt(t.slice(0, n)) : t.slice(0, n);
  dlgTxt.innerHTML = esc(vis) + '<span class="hid">' + esc(t.slice(n)) + '</span>';
  dlg.classList.toggle('full', n >= t.length);
}
function updateDialog() {
  if (!D.on) return;
  const now = performance.now(), len = D.text.length;
  if (D.spoken && D.ok) D.shown = len;
  else if (D.started && D.bIdx > 0) { let i = D.bIdx; while (i < len && D.text[i] !== ' ') i++; D.shown = Math.max(D.shown, Math.min(len, i)); }
  else if (D.started) D.shown = Math.max(D.shown, Math.min(len, (now - D.started) / 1000 * D.cps));
  else if (D.spoken && !D.ok) D.shown = Math.min(len, (now - D.t0) / 1000 * 40);
  else if (!TTS.on || !TTS.ok) D.shown = Math.min(len, (now - D.t0) / 1000 * 40);
  if (window.CY && CY.txtK() > 0 && Math.random() < 0.25) D.lastShown = -1;
  renderLine();
  if (pcv.style.display !== 'none' && fr(T * 12) < 0.25) drawPortrait(pctx, D.who === 'radio' || (D.opts.radio && D.who === 'felix') ? 'radio' : D.who, T, talkingNow === D.who);
  // auto-advance
  const voiceDone = D.spoken || !TTS.on || !TTS.ok;
  if (SET.auto && !paused && voiceDone && D.shown >= len) {
    if (!D.doneAt) D.doneAt = now;
    const silentRead = (!TTS.on || !TTS.ok || !D.ok) ? Math.max(1300, len * 38) : 0;
    const extra = D.opts.quick ? 120 : 650;
    if (now - D.doneAt > extra + silentRead) advance(true);
  }
}
function advance(auto) {
  if (!D.on) return;
  if (!auto && D.shown < D.text.length) { D.shown = D.text.length; if (!D.started) D.spoken = D.spoken || !TTS.on; renderLine(); D.doneAt = performance.now(); return; }
  TTS.stop();
  const r = D.resolve; D.on = false; D.resolve = null; talkingNow = null;
  dlg.className = ''; AU.setDuck(1);
  if (!auto) AU.sfx('ui');
  if (r) r();
}

/* choices */
let choiceResolve = null;
function choose(opts) {
  return new Promise(res => {
    const box = $('#choices'); box.innerHTML = '';
    opts.forEach((o, i) => { const b = document.createElement('button'); b.className = 'btn choice'; b.innerHTML = '<b>' + (i + 1) + '</b> ' + esc(o); b.onclick = () => pick(i); box.appendChild(b); });
    box.classList.add('show'); choiceResolve = res;
    AU.sfx('choice');
    setTimeout(() => { const f = box.querySelector('button'); if (f && usingPad) f.focus(); }, 50);
  });
}
function pick(i) { if (!choiceResolve) return; const r = choiceResolve; choiceResolve = null; $('#choices').classList.remove('show'); AU.sfx('ui'); r(i); }

/* hints */
let hintTimer = 0;
function hint(text) { const h = $('#hint'); h.textContent = text; h.classList.add('show'); clearTimeout(hintTimer); hintTimer = setTimeout(() => h.classList.remove('show'), 7000); return Promise.resolve(); }

/* names */
async function getName(id) {
  if (hasName(id) || !NAMES[id]) return;
  ST.names.push(id); updateHud();
  const nm = NAMES[id], box = $('#nameToast');
  box.querySelector('.nm').textContent = nm.n; box.querySelector('.ds').textContent = nm.d;
  box.classList.add('show'); AU.sfx('name');
  await sleep(400);
  await say('record', nm.n + '. ' + nm.d, { nameCard: 1 });
  box.classList.remove('show');
}

/* history cards */
function card(id, replay) {
  return new Promise(async res => {
    const C = CARDS[id], box = $('#card'), body = box.querySelector('.body');
    if (!SAVE.cards.includes(id)) { SAVE.cards.push(id); persist(); }
    box.querySelector('.title').textContent = C.title; box.querySelector('.place').textContent = C.place;
    body.innerHTML = ''; box.querySelector('.cont').style.visibility = 'hidden';
    box.classList.add('show'); box.scrollTop = 0; dlg.className = ''; overlayStack.push('card');
    const prevMood = AU.mood; if (!replay) AU.setMood('archive');
    let skip = false, closed = false;
    box.onclick = e => { if (e.target.classList.contains('cont')) return; skip = true; TTS.stop(); };
    cardSkip = () => { skip = true; TTS.stop(); };
    const all = C.paras.map(p => ({ t: p })).concat([{ t: C.lesson, lesson: 1 }]);
    for (const p of all) {
      if (closed) break;
      const el = document.createElement('p'); el.textContent = p.t; if (p.lesson) el.className = 'lesson';
      body.appendChild(el); requestAnimationFrame(() => el.classList.add('in'));
      el.scrollIntoView({ behavior: 'smooth', block: 'end' });
      skip = false;
      if (TTS.on && TTS.ok) {
        const sp = TTS.speak((p.lesson ? 'The lesson. ' : '') + p.t, 'record', {});
        const t0 = performance.now();
        while (!skip) { const r = await Promise.race([sp.then(() => 'done'), sleep(100).then(() => 'tick')]); if (r === 'done') break; if (paused) continue; if (performance.now() - t0 > 60000) break; }
        if (!skip) await sleep(450);
      } else { const t0 = performance.now(); while (!skip && performance.now() - t0 < Math.max(2500, p.t.length * 45)) await sleep(100); }
    }
    const cont = box.querySelector('.cont'); cont.style.visibility = 'visible'; if (usingPad) cont.focus();
    cardSkip = null;
    cont.onclick = () => { closed = true; TTS.stop(); box.classList.remove('show'); box.onclick = null; overlayStack = overlayStack.filter(o => o !== 'card'); if (!replay) AU.setMood(prevMood); AU.sfx('ui'); res(); };
  });
}
let cardSkip = null;

/* chapters */
async function startChapter(id) {
  F.ch = id; ST.ch = id;
  const snap = { ch: id, flags: JSON.parse(JSON.stringify(F)), names: ST.names.slice(), items: ST.items.slice() };
  SAVE.run = snap; SAVE.chapters[id] = snap; persist();
  for (const k in PROPS) delete PROPS[k];
  const C = CHAPTERS.find(c => c.id === id), box = $('#chap');
  box.querySelector('.t').textContent = C.title; box.querySelector('.s').textContent = C.sub;
  FX.blackK = 1; box.classList.add('show'); AU.sfx('chapter'); music('none');
  await wait(3200);
  box.classList.remove('show');
  if (scene) FX.iris = 0;
  FX.blackK = 0;
  await CHAPTER_START[id]();
}

/* the end */
function theEnd(eid) {
  return new Promise(res => {
    if (!SAVE.endings.includes(eid)) SAVE.endings.push(eid);
    SAVE.run = null; persist();
    mode = 'end'; music('hope');
    const E = ENDINGS[eid], box = $('#endScreen');
    box.querySelector('.en').textContent = E.n; box.querySelector('.ed').textContent = E.d;
    const kept = NAME_ORDER.filter(hasName).length;
    box.querySelector('.kept').textContent = 'You kept ' + kept + ' of ' + NAME_ORDER.length + ' names' + (hasName('rosa') ? ', and one more' : '') + '.';
    box.querySelector('.list').innerHTML = NAME_ORDER.concat(hasName('rosa') ? ['rosa'] : []).map(id => hasName(id) ? '<li>' + esc(NAMES[id].n) + '</li>' : '<li class="lost">· · · rubbed out · · ·</li>').join('');
    box.querySelector('.found').textContent = 'Endings found: ' + SAVE.endings.length + ' of 4';
    box.classList.add('show'); overlayStack.push('end');
    box.querySelector('.again').onclick = () => { box.classList.remove('show'); overlayStack = overlayStack.filter(o => o !== 'end'); showTitle(); res(); };
    box.querySelector('.recB').onclick = () => openJournal('record');
    if (usingPad) setTimeout(() => box.querySelector('.again').focus(), 100);
  });
}

/* ---------- input ---------- */
const keys = {};
let lensKey = false, lensBtn = false, lensPad = false, usingPad = false;
let ptr = { down: false, id: null, x0: 0, y0: 0, t0: 0, x: 0, y: 0, hold: false };
let overlayStack = [];
function worldX(clientX) { const r = cv.getBoundingClientRect(); return (clientX - r.left) / r.width * VW + cam; }
function worldY(clientY) { const r = cv.getBoundingClientRect(); return (clientY - r.top) / r.height * VH + camY; }
function freeRoam() { return mode === 'play' && busy === 0 && !paused && !D.on && !choiceResolve && overlayStack.length === 0 && FX.iris > 0.9; }

cv.addEventListener('pointerdown', e => {
  AU.init(); usingPad = false;
  ptr = { down: true, id: e.pointerId, x0: e.clientX, y0: e.clientY, t0: performance.now(), x: e.clientX, y: e.clientY, hold: false };
  try { cv.setPointerCapture(e.pointerId); } catch (er) {}
});
cv.addEventListener('pointermove', e => { if (!ptr.down || e.pointerId !== ptr.id) return; ptr.x = e.clientX; ptr.y = e.clientY; if (Math.hypot(ptr.x - ptr.x0, ptr.y - ptr.y0) > 14) ptr.hold = true; });
const endPtr = e => {
  if (!ptr.down || e.pointerId !== ptr.id) return;
  ptr.down = false;
  const short = performance.now() - ptr.t0 < 300 && !ptr.hold;
  if (short) onTap(e.clientX, e.clientY);
  else if (mode === 'play' || mode === 'chase' || mode === 'catch') { if (jack.target != null && !jack.hot) jack.target = null; }
};
cv.addEventListener('pointerup', endPtr); cv.addEventListener('pointercancel', endPtr);
dlg.addEventListener('pointerdown', e => { e.preventDefault(); AU.init(); advance(false); });
$('#nameToast').addEventListener('pointerdown', () => { if (D.on) advance(false); });

function onTap(cx, cy) {
  if (D.on) { advance(false); return; }
  const wx = worldX(cx), wy = worldY(cy);
  if (mode === 'chase') { const h = GAME.hideAt && GAME.hideAt(wx); if (h) { jack.target = h.x; jack.hot = { chaseHide: h }; return; } jack.target = clamp(wx, scene.L.bounds[0], scene.L.bounds[1]); return; }
  if (mode === 'catch') { jack.target = wx; return; }
  if (!freeRoam()) return;
  const hs = activeHots().filter(h => Math.abs(wx - h.x) < Math.max(h.r, 46) && wy > h.y - 120 && wy < h.y + 130);
  if (hs.length) { hs.sort((a, b) => Math.abs(wx - a.x) - Math.abs(wx - b.x)); goHot(hs[0]); return; }
  jack.target = clamp(wx, scene.L.bounds[0], scene.L.bounds[1]); jack.hot = null;
}
function goHot(h) {
  if (Math.abs(jack.x - h.x) <= h.r) { runHot(h); return; }
  jack.target = clamp(h.x + (jack.x < h.x ? -h.r * 0.6 : h.r * 0.6), scene.L.bounds[0], scene.L.bounds[1]); jack.hot = h;
}
function runHot(h) {
  jack.target = null; jack.hot = null; jack.face = h.x >= jack.x ? 1 : -1;
  runScript(h.run);
}
function activeHots() { return scene && mode === 'play' ? (scene.L.hot || []).filter(h => !h.when || h.when()) : []; }
function nearestHot() {
  let best = null, bd = 1e9;
  for (const h of activeHots()) { const d = Math.abs(h.x - jack.x); if (d <= h.r && d < bd) { bd = d; best = h; } }
  return best;
}
function interact() {
  if (D.on) { advance(false); return; }
  if (cardSkip) { cardSkip(); return; }
  if (mode === 'chase' && GAME.toggleHide) { GAME.toggleHide(); return; }
  if (!freeRoam()) return;
  const h = nearestHot(); if (h) runHot(h);
}

window.addEventListener('keydown', e => {
  AU.init(); usingPad = false;
  const k = e.key.toLowerCase();
  if (k === 'escape') { e.preventDefault(); backAction(); return; }
  if (overlayStack.length || choiceResolve) {
    if (['arrowup', 'arrowdown', 'arrowleft', 'arrowright'].includes(k)) { e.preventDefault(); navFocus(k.slice(5)); return; }
    if (choiceResolve && /^[1-4]$/.test(k)) { pick(+k - 1); return; }
    if ((k === ' ' || k === 'e') && cardSkip && document.activeElement.tagName !== 'BUTTON') { cardSkip(); e.preventDefault(); return; }
    return;
  }
  if (D.on && (k === ' ' || k === 'enter' || k === 'e')) { e.preventDefault(); advance(false); return; }
  if (k === 'e' || k === 'enter' || k === ' ') { e.preventDefault(); interact(); return; }
  if (k === 'l' || k === 'shift') lensKey = true;
  if (k === 'j') openJournal('names');
  keys[k] = true;
  if (k.startsWith('arrow')) e.preventDefault();
});
window.addEventListener('keyup', e => { const k = e.key.toLowerCase(); keys[k] = false; if (k === 'l' || k === 'shift') lensKey = false; });
window.addEventListener('blur', () => { for (const k in keys) keys[k] = false; lensKey = false; });

/* lens button (hold) */
const lensEl = $('#bLens');
lensEl.addEventListener('pointerdown', e => { e.preventDefault(); e.stopPropagation(); AU.init(); lensBtn = true; try { lensEl.setPointerCapture(e.pointerId); } catch (er) {} });
['pointerup', 'pointercancel', 'lostpointercapture'].forEach(ev => lensEl.addEventListener(ev, () => { lensBtn = false; }));
$('#bMenu').onclick = () => openMenu();
$('#bJournal').onclick = () => openJournal('names');

/* gamepad */
let padPrev = [];
function pollPad() {
  const pads = navigator.getGamepads ? navigator.getGamepads() : [];
  const p = pads && Array.from(pads).find(x => x && x.connected);
  if (!p) return { x: 0 };
  const b = i => p.buttons[i] && p.buttons[i].pressed;
  const pressed = i => b(i) && !padPrev[i];
  let ax = Math.abs(p.axes[0]) > 0.3 ? p.axes[0] : 0;
  if (b(14)) ax = -1; if (b(15)) ax = 1;
  if (p.buttons.some(x => x.pressed) || ax) { if (!usingPad) usingPad = true; AU.init(); }
  lensPad = b(2) || b(5) || b(7) || b(6);
  if (overlayStack.length || choiceResolve) {
    if (pressed(12)) navFocus('up'); if (pressed(13)) navFocus('down'); if (pressed(14)) navFocus('left'); if (pressed(15)) navFocus('right');
    const ay = Math.abs(p.axes[1]) > 0.6 ? Math.sign(p.axes[1]) : 0;
    if (ay && !padPrev.ay) navFocus(ay < 0 ? 'up' : 'down'); padPrev.ay = ay;
    if (pressed(0)) { const a = document.activeElement; if (a && a.tagName === 'BUTTON' && a.offsetParent) a.click(); else if (cardSkip) cardSkip(); else navFocus('down'); }
    if (pressed(1) || pressed(9)) backAction();
    ax = 0;
  } else {
    if (pressed(0)) interact();
    if (pressed(9)) openMenu();
    if (pressed(3)) openJournal('names');
    if (pressed(1) && D.on) advance(false);
  }
  padPrev = p.buttons.map(x => x.pressed); padPrev.ay = padPrev.ay;
  return { x: ax };
}
function topOverlay() {
  const ids = ['settings', 'journal', 'menu', 'catalogue', 'namesGame', 'card', 'endScreen', 'title'];
  for (const id of ids) { const el = document.getElementById(id); if (el && el.classList.contains('show')) return el; }
  if (choiceResolve) return $('#choices');
  return null;
}
function navFocus(dir) {
  const o = topOverlay(); if (!o) return;
  const els = Array.from(o.querySelectorAll('button, select, input')).filter(e => e.offsetParent && !e.disabled);
  if (!els.length) return;
  const cur = document.activeElement;
  if (!els.includes(cur)) { els[0].focus(); return; }
  if (cur.tagName === 'INPUT' && cur.type === 'range' && (dir === 'left' || dir === 'right')) { cur.value = +cur.value + (dir === 'left' ? -1 : 1) * (+cur.step || 0.1); cur.dispatchEvent(new Event('input')); return; }
  const r0 = cur.getBoundingClientRect(), c0 = [r0.left + r0.width / 2, r0.top + r0.height / 2];
  let best = null, bd = 1e9;
  for (const el of els) {
    if (el === cur) continue;
    const r = el.getBoundingClientRect(), c = [r.left + r.width / 2, r.top + r.height / 2], dx = c[0] - c0[0], dy = c[1] - c0[1];
    const ok = dir === 'up' ? dy < -4 : dir === 'down' ? dy > 4 : dir === 'left' ? dx < -4 : dx > 4;
    if (!ok) continue;
    const d = (dir === 'up' || dir === 'down') ? Math.abs(dy) + Math.abs(dx) * 2 : Math.abs(dx) + Math.abs(dy) * 2;
    if (d < bd) { bd = d; best = el; }
  }
  if (best) { best.focus(); best.scrollIntoView({ block: 'nearest' }); AU.sfx('ui'); }
}
function backAction() {
  const o = topOverlay();
  if (!o) { if (mode === 'play' || mode === 'chase' || mode === 'catch') openMenu(); return; }
  if (o.id === 'settings') closeSettings();
  else if (o.id === 'journal') closeJournal();
  else if (o.id === 'menu') closeMenu();
  else if (o.id === 'catalogue' && GAME.closeCatalogue) GAME.closeCatalogue();
}

/* ---------- menus ---------- */
function showOverlay(id) { const el = document.getElementById(id); el.classList.add('show'); if (!overlayStack.includes(id)) overlayStack.push(id); if (usingPad) setTimeout(() => { const b = el.querySelector('button, select, input'); if (b) b.focus(); }, 60); }
function hideOverlay(id) { document.getElementById(id).classList.remove('show'); overlayStack = overlayStack.filter(o => o !== id); }
function openMenu() { if (mode === 'title' || mode === 'end') return; paused = true; showOverlay('menu'); }
function closeMenu() { hideOverlay('menu'); paused = false; }
$('#mResume').onclick = closeMenu;
$('#mJournal').onclick = () => openJournal('names');
$('#mSettings').onclick = openSettings;
$('#mQuit').onclick = () => { closeMenu(); TTS.stop(); location.reload(); };

function openJournal(tab) {
  if (mode === 'title' && tab !== 'record') return;
  const wasPaused = paused; paused = true; $('#journal').dataset.wp = wasPaused ? 1 : 0;
  showOverlay('journal'); journalTab(tab || 'names');
}
function closeJournal() { hideOverlay('journal'); if ($('#journal').dataset.wp !== '1') paused = false; }
$('#jClose').onclick = closeJournal;
$$('#journal .tabs button').forEach(b => b.onclick = () => journalTab(b.dataset.tab));
function journalTab(tab) {
  $$('#journal .tabs button').forEach(b => b.classList.toggle('on', b.dataset.tab === tab));
  const body = $('#journal .jbody');
  if (tab === 'names') {
    const kept = NAME_ORDER.filter(hasName).length;
    body.innerHTML = '<p class="jh">THE SECOND LEDGER · ' + kept + ' of ' + NAME_ORDER.length + ' names kept</p><ol class="ledger">' +
      NAME_ORDER.concat(hasName('rosa') ? ['rosa'] : []).map(id => hasName(id) ? '<li><b>' + esc(NAMES[id].n) + '</b><span>' + esc(NAMES[id].d) + '</span></li>' : '<li class="lost"><b>· · · rubbed out · · ·</b><span>Somewhere a smudge. Hold the lens near it.</span></li>').join('') + '</ol>';
  } else if (tab === 'record') {
    body.innerHTML = '<p class="jh">THE REAL RECORD · the history behind the story</p>' + CARD_ORDER.map(id => SAVE.cards.includes(id) ? '<button class="btn rec" data-id="' + id + '"><b>' + esc(CARDS[id].title) + '</b><span>' + esc(CARDS[id].place) + '</span></button>' : '<div class="rec lockd">· · · not yet uncovered · · ·</div>').join('');
    body.querySelectorAll('button.rec').forEach(b => b.onclick = async () => { hideOverlay('journal'); await card(b.dataset.id, true); showOverlay('journal'); });
  } else if (tab === 'items') {
    const IT = { lens: ['THE INK LENS', 'Ground from the bottom of an inkwell. Hold it up to see what was rubbed out.'], negative: ['THE WEDDING NEGATIVE', 'Otto\'s original. Two people laughing at a terrible joke.'], ledger: ['THE SECOND LEDGER', 'Felix\'s black book. Every page full of names.'] };
    body.innerHTML = '<p class="jh">POCKETS</p>' + (ST.items.length ? ST.items.map(i => '<div class="it"><b>' + IT[i][0] + '</b><span>' + IT[i][1] + '</span></div>').join('') : '<p>Lint. A bus ticket. Nothing useful.</p>');
  } else {
    body.innerHTML = '<p class="jh">HOW TO PLAY</p><div class="help">' +
      '<p><b>Walk:</b> tap or hold on the floor · A / D or arrows · left stick</p>' +
      '<p><b>Look, talk, use:</b> tap the thing · E, Enter or Space when close · A button</p>' +
      '<p><b>Lens:</b> hold the LENS button · L or Shift · X, RB or a trigger. Pink smudges mean something was erased: hold the lens near them to win back a name.</p>' +
      '<p><b>Dialogue:</b> every line is spoken. Tap to show the whole line, tap again to go on. Auto-advance and voices are in SETTINGS.</p>' +
      '<p><b>Journal:</b> J or Y. <b>Menu:</b> Esc or Start.</p></div>';
  }
  if (usingPad) setTimeout(() => { const b = $('#journal .tabs button.on'); if (b) b.focus(); }, 50);
}

function openSettings() {
  showOverlay('settings');
  const s = $('#settings');
  s.querySelector('#sVoice').textContent = SET.voice ? 'ON' : 'OFF';
  s.querySelector('#sAuto').textContent = SET.auto ? 'ON' : 'OFF';
  s.querySelector('#sFx').textContent = SET.fx ? 'ON' : 'OFF';
  s.querySelector('#sText').textContent = { s: 'SMALL', m: 'MEDIUM', l: 'LARGE' }[SET.text];
  s.querySelector('#sRate').value = SET.rate; s.querySelector('#sMusic').value = SET.music; s.querySelector('#sSfx').value = SET.sfx;
  fillVoices();
}
function closeSettings() { hideOverlay('settings'); applySettings(); }
function fillVoices() {
  const sel = $('#sJack'); if (!sel) return;
  sel.innerHTML = '<option value="">Automatic</option>' + TTS.voices.map(v => '<option' + (v.name === SET.jackVoice ? ' selected' : '') + ' value="' + esc(v.name) + '">' + esc(v.name + ' (' + v.lang + ')') + '</option>').join('');
  $('#sNoVoice').style.display = TTS.ok && TTS.voices.length ? 'none' : 'block';
}
function onVoicesReady() { fillVoices(); }
$('#sVoice').onclick = () => { SET.voice = !SET.voice; $('#sVoice').textContent = SET.voice ? 'ON' : 'OFF'; applySettings(); };
$('#sAuto').onclick = () => { SET.auto = !SET.auto; $('#sAuto').textContent = SET.auto ? 'ON' : 'OFF'; applySettings(); };
$('#sFx').onclick = () => { SET.fx = !SET.fx; $('#sFx').textContent = SET.fx ? 'ON' : 'OFF'; applySettings(); };
$('#sText').onclick = () => { SET.text = { s: 'm', m: 'l', l: 's' }[SET.text]; $('#sText').textContent = { s: 'SMALL', m: 'MEDIUM', l: 'LARGE' }[SET.text]; applySettings(); };
$('#sRate').oninput = e => { SET.rate = +e.target.value; applySettings(); };
$('#sMusic').oninput = e => { SET.music = +e.target.value; applySettings(); };
$('#sSfx').oninput = e => { SET.sfx = +e.target.value; applySettings(); };
$('#sJack').onchange = e => { SET.jackVoice = e.target.value; applySettings(); };
$('#sTest').onclick = () => { AU.init(); TTS.unlock(); TTS.speak('The rain falls black here, and the gutters run like fountain pens.', 'jack', {}); };
$('#sClose').onclick = closeSettings;

/* ---------- title ---------- */
function showTitle() {
  mode = 'title'; busy = 0; paused = false; D.on = false; dlg.className = '';
  for (const k in PROPS) delete PROPS[k];
  F = {}; ST.names = []; ST.items = [];
  loadScene('street', 1800, -1); PROPS.rm_street = 1665; FX.iris = 1; FX.whiteK = 0; FX.blackK = 0;
  if (AU.on) AU.setMood('noir');
  $('#hud').classList.remove('show');
  $('#tContinue').style.display = SAVE.run ? '' : 'none';
  const chs = Object.keys(SAVE.chapters || {});
  $('#tChapters').style.display = chs.length > 1 ? '' : 'none';
  $('#tRecord').style.display = SAVE.cards.length ? '' : 'none';
  showOverlay('title');
}
function beginRun(snap) {
  AU.init(); TTS.unlock();
  hideOverlay('title'); $('#chapList').classList.remove('show');
  F = snap ? JSON.parse(JSON.stringify(snap.flags)) : {};
  ST.names = snap ? snap.names.slice() : []; ST.items = snap ? snap.items.slice() : [];
  mode = 'play'; $('#hud').classList.add('show'); updateHud();
  runScript(() => startChapter(snap ? snap.ch : 'pro'));
}
$('#tNew').onclick = () => beginRun(null);
$('#tContinue').onclick = () => beginRun(SAVE.run);
$('#tChapters').onclick = () => {
  const box = $('#chapList'); box.innerHTML = '';
  CHAPTERS.forEach(C => { if (!SAVE.chapters[C.id]) return; const b = document.createElement('button'); b.className = 'btn'; b.innerHTML = '<b>' + C.title + '</b> · ' + esc(C.sub); b.onclick = () => beginRun(SAVE.chapters[C.id]); box.appendChild(b); });
  box.classList.toggle('show');
  if (usingPad) setTimeout(() => { const b = box.querySelector('button'); if (b) b.focus(); }, 50);
};
$('#tRecord').onclick = () => { AU.init(); openJournal('record'); };
$('#tSettings').onclick = () => { AU.init(); openSettings(); };

function updateHud() {
  $('#nCount').textContent = NAME_ORDER.filter(hasName).length;
  lensEl.style.display = hasItem('lens') ? '' : 'none';
}

/* ---------- update ---------- */
let rainK = 0, lensOn = false, lensHeat = 0, lensCool = 0, scareTimer = 40, stepAcc = 0, peek = null;
const drops = [];
function update(dt, pad) {
  if (!scene) return;
  if (FX.flashK > 0) FX.flashK = Math.max(0, FX.flashK - dt * 2.5);
  if (FX.scareK > 0) FX.scareK = Math.max(0, FX.scareK - dt * 1.4);
  if (FX.shakeT > 0) FX.shakeT -= dt; else FX.shakeA = 0;
  if (paused) return;
  const Lg = scene.L, ground = scene.ground;
  // player input
  let dir = 0;
  const roam = freeRoam(), action = mode === 'chase' || mode === 'catch';
  if ((roam || action) && !jack.hidden) {
    if (keys.a || keys.arrowleft) dir = -1; if (keys.d || keys.arrowright) dir = 1;
    if (pad.x) dir = Math.sign(pad.x);
    if (ptr.down && ptr.hold) { jack.target = clamp(worldX(ptr.x), Lg.bounds[0], Lg.bounds[1]); jack.hot = null; }
    else if (ptr.down && performance.now() - ptr.t0 > 300) { jack.target = clamp(worldX(ptr.x), Lg.bounds[0], Lg.bounds[1]); jack.hot = null; }
  }
  if (jack.stun > 0) { jack.stun -= dt; dir = 0; }
  const spd = mode === 'chase' ? 245 : mode === 'catch' ? 270 : jack.speed;
  let mv = 0;
  if (dir) { jack.target = null; jack.hot = null; mv = dir * spd * dt; jack.face = dir; }
  else if (jack.target != null && jack.stun <= 0) {
    const d = jack.target - jack.x;
    if (Math.abs(d) < 4) { jack.target = null; if (jack._arrive) { const r = jack._arrive; jack._arrive = null; r(); } if (jack.hot) { const h = jack.hot; jack.hot = null; if (h.chaseHide) GAME.toggleHide(true); else if (roam) runHot(h); } }
    else { mv = Math.sign(d) * Math.min(Math.abs(d), (busy && !action ? 150 : spd) * dt); jack.face = Math.sign(d); }
  }
  if (!roam && !action && !busy) mv = 0;
  if (mv) {
    jack.x = clamp(jack.x + mv, Lg.bounds[0], Lg.bounds[1]); jack.moving = true;
    jack.walk += Math.abs(mv) / 15;
    stepAcc += Math.abs(mv); if (stepAcc > 52) { stepAcc = 0; AU.sfx('step', { wet: scene.A.outdoor && rainK > 0.3 }); }
  } else jack.moving = false;
  // actors
  for (const k in actors) {
    const a = actors[k];
    if (a.target != null) {
      const d = a.target - a.x;
      if (Math.abs(d) < 3) { a.target = null; a.moving = false; if (a._arrive) { const r = a._arrive; a._arrive = null; r(); } }
      else { const m = Math.sign(d) * Math.min(Math.abs(d), a.speed * dt); a.x += m; a.walk += Math.abs(m) / 15; a.moving = true; a.face = Math.sign(d); }
    } else a.moving = false;
  }
  // lens
  const want = (lensKey || lensBtn || lensPad) && hasItem('lens') && lensCool <= 0;
  lensOn = want && (roam || (mode === 'play' && busy === 0 && !D.on));
  if (lensCool > 0) lensCool -= dt;
  if (lensOn && roam) {
    const lx = jack.x + jack.face * 85, ly = ground - 150, R = 175;
    for (const g of (Lg.ghosts || [])) {
      if (g.when && !g.when()) continue;
      const done = g.noname ? F['ghost_' + g.id] : hasName(g.id);
      if (done) continue;
      const gy = g.kind === 'print' || g.kind === 'badge' || g.kind === 'bust' ? g.y - 40 : g.y - 110;
      const d = Math.hypot(g.x - lx, gy - ly);
      if (d < R * 0.8) {
        ghostProg[g.id] = (ghostProg[g.id] || 0) + dt / 1.1;
        if (ghostProg[g.id] >= 1) {
          ghostProg[g.id] = 1;
          runScript(async () => { AU.sfx('flash'); flash(P.pink, 0.35); if (g.noname) F['ghost_' + g.id] = 1; else await getName(g.id); if (g.after) await g.after(); if (Lg.onName) await Lg.onName(g.id); });
        }
      } else ghostProg[g.id] = Math.max(0, (ghostProg[g.id] || 0) - dt * 0.5);
    }
    if (Lg.danger) { lensHeat += dt / 8; if (lensHeat >= 1) { lensHeat = 0; lensCool = 3; runScript(async () => { await scare(1); hint('Too long behind the glass. Something looked back.'); }); } }
  } else lensHeat = Math.max(0, lensHeat - dt / 4);
  jack.pose = lensOn ? 'lens' : null;
  // ambient: him, at the edge of things
  if (Lg.danger && roam) {
    scareTimer -= dt;
    if (scareTimer <= 0) { scareTimer = 45 + Math.random() * 50; peek = { x: cam + (Math.random() < 0.5 ? VW * 0.12 : VW * 0.88), t: 1.6 }; AU.sfx('squeak', { n: 2 }); }
  }
  if (peek) { peek.t -= dt; if (peek.t <= 0) peek = null; }
  // camera
  const lead = mode === 'chase' ? 70 : jack.face * 50;
  const maxCam = Math.max(0, scene.w - VW);
  camT = scene.w <= VW ? (scene.w - VW) / 2 : clamp((camFocus != null ? camFocus : mode === 'catch' ? 1340 : jack.x) - VW / 2 + (mode === 'catch' || camFocus != null ? 0 : lead), 0, maxCam);
  if (mode === 'title') camT = 1250 + Math.sin(T * 0.08) * 380;
  cam += (camT - cam) * Math.min(1, dt * 3.2);
  const tilt = !portraitMode && (D.on || choiceResolve || overlayStack.includes('namesGame')) && !(D.opts && D.opts.nameCard) ? 66 : 0;
  camY += (tilt - camY) * Math.min(1, dt * 4);
  if (GAME.update) GAME.update(dt);
  if (window.CY) { MON.update(dt); CY.update(dt); }
}

/* ---------- render ---------- */
function render() {
  const c = ctx;
  c.setTransform(1, 0, 0, 1, 0, 0);
  c.fillStyle = '#000'; c.fillRect(0, 0, cv.width, cv.height);
  if (!scene) return;
  c.setTransform(SC, 0, 0, SC, 0, 0);
  c.lineJoin = 'round'; c.lineCap = 'round';
  const A = scene.A, Lg = scene.L, ground = scene.ground;
  const sx = FX.shakeA ? (Math.random() - 0.5) * FX.shakeA : 0, sy = FX.shakeA ? (Math.random() - 0.5) * FX.shakeA : 0;
  c.save(); c.translate(0, -camY);
  // far layer
  if (farC) { const px = Math.max(0, cam) * 0.35; c.drawImage(farC, Math.max(0, px * bgS), 0, VW * bgS, VH * bgS, sx * 0.3, 0, VW, VH); }
  // painted background
  const srcX = cam * bgS;
  if (cam < 0) { c.fillStyle = '#000'; c.fillRect(0, 0, VW, VH); }
  c.drawImage(bgC, Math.max(0, srcX), 0, Math.min(VW * bgS, bgC.width - Math.max(0, srcX)), (VH + EXTRA) * bgS, Math.max(0, -cam) + sx, sy, Math.min(VW, scene.w - Math.max(0, cam)), VH + EXTRA);
  c.save(); c.translate(-cam + sx, sy);
  if (A.dyn) A.dyn(c, T);
  if (peek) { c.save(); c.globalAlpha = Math.min(1, peek.t) * 0.55; drawRubber(c, { x: peek.x, y: ground - 4, face: peek.x > jack.x ? -1 : 1, t: T, scale: 0.8 }); c.restore(); }
  // revealed ghosts stay faintly visible; unrevealed show only in the lens
  for (const g of (Lg.ghosts || [])) {
    if (g.when && !g.when()) continue;
    const done = g.noname ? F['ghost_' + g.id] : hasName(g.id);
    if (done) drawGhost(c, g, T, 0.28);
  }
  const drawA = (a) => {
    if (a.def.when && !a.def.when()) return;
    const big = a.def.big ? 1.12 : 1, y = a.def.podium ? 330 : ground;
    drawActor(c, a.id, { x: a.x, y, face: a.face, walk: a.walk, moving: a.moving, talk: talkingNow === a.id && (a.id !== 'clerk' || a.key === 'clerk'), t: T, seed: a.seed, scale: big * (a.k || 1), pose: a.def.stamp ? 'stamp' : null, glow: a.glow || 0, faces: a.id === 'rubber' && PROPS.rm_faces, reach: a.reach });
  };
  for (const k in actors) if (actors[k].def.desk || actors[k].def.podium || actors[k].def.behind) drawA(actors[k]);
  if (A.mid) A.mid(c, T);
  for (const k in actors) if (!(actors[k].def.desk || actors[k].def.podium || actors[k].def.behind)) drawA(actors[k]);
  if (GAME.drawBehind) GAME.drawBehind(c, T);
  if (mode !== 'title' && jack.visible && !jack.hidden) drawChar(c, LOOKS.jack, { x: jack.x, y: ground, face: jack.face, walk: jack.walk, moving: jack.moving, talk: talkingNow === 'jack', t: T, pose: jack.pose });
  if (GAME.draw) GAME.draw(c, T);
  if (window.MON) MON.draw(c, T);
  if (A.front) A.front(c, T);
  c.restore();
  // safelight red
  if (A.red) { c.save(); c.globalCompositeOperation = 'multiply'; c.fillStyle = '#ff5040'; c.fillRect(0, 0, VW, VH + EXTRA); c.restore(); }
  // darkness with light holes
  if (A.dark) drawLights(A.lights(T), A.dark, ground);
  // the lens
  if (lensOn) drawLensFX(c, ground);
  // prompts
  if (mode === 'play' && freeRoam()) drawPrompts(c);
  c.restore();
  // rain
  if (A.outdoor && rainK > 0) drawRain(c, ground - camY);
  if (GAME.hud) GAME.hud(c, T);
  if (window.CY && mode === 'play') CY.hud(c);
  // glitches, then film
  if (window.CY) CY.draw(c);
  postFX(c);
  // overlays: scare, flash, white, iris
  if (FX.scareK > 0) drawScare(c, VW, VH, T, FX.scareK);
  if (FX.flashK > 0) { c.fillStyle = FX.flashC; c.globalAlpha = FX.flashK; c.fillRect(0, 0, VW, VH); c.globalAlpha = 1; }
  if (FX.whiteK > 0) { c.fillStyle = '#f4f0e6'; c.globalAlpha = FX.whiteK; c.fillRect(0, 0, VW, VH); c.globalAlpha = 1; }
  if (FX.blackK > 0) { c.fillStyle = '#000'; c.globalAlpha = FX.blackK; c.fillRect(0, 0, VW, VH); c.globalAlpha = 1; }
  if (FX.iris < 1) {
    const cx = clamp(jack.x - cam, 80, VW - 80), cy = ground - 120 - camY, R = FX.iris * Math.hypot(VW, VH);
    c.fillStyle = '#000'; c.beginPath(); c.rect(0, 0, VW, VH); c.arc(cx, cy, Math.max(0.1, R), 0, Math.PI * 2, true); c.fill('evenodd');
  }
}
function drawLights(list, dark, ground) {
  const k = LC.width / VW;
  lc.setTransform(1, 0, 0, 1, 0, 0); lc.globalCompositeOperation = 'source-over';
  lc.clearRect(0, 0, LC.width, LC.height);
  lc.fillStyle = 'rgba(8,5,4,' + dark + ')'; lc.fillRect(0, 0, LC.width, LC.height);
  lc.globalCompositeOperation = 'destination-out';
  lc.setTransform(k, 0, 0, k, -cam * k, 0);
  for (const Lt of list) {
    if (Lt.x + Lt.r < cam - 50 || Lt.x - Lt.r > cam + VW + 50) continue;
    if (Lt.cone) {
      const g = lc.createLinearGradient(0, Lt.y, 0, ground + 40); g.addColorStop(0, 'rgba(0,0,0,' + Lt.a + ')'); g.addColorStop(1, 'rgba(0,0,0,' + (Lt.a * 0.55) + ')');
      lc.fillStyle = g; lc.beginPath(); lc.moveTo(Lt.x - 16, Lt.y); lc.lineTo(Lt.x + 16, Lt.y); lc.lineTo(Lt.x + Lt.r * 0.6, ground + 40); lc.lineTo(Lt.x - Lt.r * 0.6, ground + 40); lc.closePath(); lc.fill();
      const r = lc.createRadialGradient(Lt.x, Lt.y, 4, Lt.x, Lt.y, 70); r.addColorStop(0, 'rgba(0,0,0,1)'); r.addColorStop(1, 'rgba(0,0,0,0)'); lc.fillStyle = r; lc.fillRect(Lt.x - 70, Lt.y - 70, 140, 140);
    } else if (Lt.blinds) {
      lc.fillStyle = 'rgba(0,0,0,' + Lt.a + ')';
      for (let i = 0; i < 8; i++) { lc.beginPath(); const y = Lt.y - 60 + i * 16; lc.moveTo(Lt.x - 140, y); lc.lineTo(Lt.x + 60, y - 40); lc.lineTo(Lt.x + 60, y - 33); lc.lineTo(Lt.x - 140, y + 7); lc.fill(); }
    } else {
      const r = lc.createRadialGradient(Lt.x, Lt.y, 6, Lt.x, Lt.y, Lt.r); r.addColorStop(0, 'rgba(0,0,0,' + Lt.a + ')'); r.addColorStop(0.55, 'rgba(0,0,0,' + (Lt.a * 0.6) + ')'); r.addColorStop(1, 'rgba(0,0,0,0)');
      lc.fillStyle = r; lc.fillRect(Lt.x - Lt.r, Lt.y - Lt.r, Lt.r * 2, Lt.r * 2);
    }
  }
  ctx.drawImage(LC, 0, 0, VW, VH + EXTRA);
  ctx.save(); ctx.globalCompositeOperation = 'screen'; ctx.translate(-cam, 0);
  for (const Lt of list) {
    if (Lt.blinds || Lt.x + Lt.r < cam || Lt.x - Lt.r > cam + VW) continue;
    const r = Lt.cone ? 110 : Lt.r * 0.7, y = Lt.cone ? Lt.y + 40 : Lt.y;
    const g = ctx.createRadialGradient(Lt.x, y, 2, Lt.x, y, r); g.addColorStop(0, Lt.pink ? 'rgba(243,143,179,0.22)' : 'rgba(255,236,200,' + (0.16 * Lt.a) + ')'); g.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.fillStyle = g; ctx.fillRect(Lt.x - r, y - r, r * 2, r * 2);
  }
  ctx.restore();
}
function drawLensFX(c, ground) {
  const lx = jack.x + jack.face * 85 - cam, ly = ground - 150, R = 175;
  c.save();
  c.fillStyle = 'rgba(14,6,12,0.55)'; c.beginPath(); c.rect(0, 0, VW, VH + EXTRA); c.arc(lx, ly, R, 0, Math.PI * 2, true); c.fill('evenodd');
  c.beginPath(); c.arc(lx, ly, R, 0, Math.PI * 2); c.clip();
  c.fillStyle = 'rgba(255,140,185,0.10)'; c.fillRect(lx - R, ly - R, R * 2, R * 2);
  c.translate(-cam, 0);
  for (const g of (scene.L.ghosts || [])) {
    if (g.when && !g.when()) continue;
    const done = g.noname ? F['ghost_' + g.id] : hasName(g.id);
    if (done) continue;
    const p = ghostProg[g.id] || 0;
    drawGhost(c, g, T, 0.55 + p * 0.45);
    if (p > 0 && p < 1) { const gy = g.kind === 'print' || g.kind === 'badge' || g.kind === 'bust' ? g.y - 40 : g.y - 110; c.strokeStyle = P.pinkL; c.lineWidth = 4; c.beginPath(); c.arc(g.x, gy, 34, -Math.PI / 2, -Math.PI / 2 + p * Math.PI * 2); c.stroke(); }
  }
  c.restore();
  // the brass rim
  c.save(); c.lineWidth = 12; c.strokeStyle = P.brass; c.beginPath(); c.arc(lx, ly, R, 0, Math.PI * 2); c.stroke();
  c.lineWidth = 3; c.strokeStyle = P.ink; c.beginPath(); c.arc(lx, ly, R + 6, 0, Math.PI * 2); c.stroke(); c.beginPath(); c.arc(lx, ly, R - 6, 0, Math.PI * 2); c.stroke();
  c.strokeStyle = 'rgba(255,255,255,0.35)'; c.lineWidth = 6; c.beginPath(); c.arc(lx, ly, R - 22, 3.6, 4.4); c.stroke();
  if (window.CY) CY.lensHud(c, lx, ly, R);
  if (lensHeat > 0.05 && scene.L.danger) { c.strokeStyle = 'rgba(243,143,179,' + (0.3 + lensHeat * 0.6) + ')'; c.lineWidth = 5; c.beginPath(); c.arc(lx, ly, R + 14, -Math.PI / 2, -Math.PI / 2 + lensHeat * Math.PI * 2); c.stroke(); }
  c.restore();
}
function drawRain(c, ground) {
  const want = Math.round(160 * rainK);
  while (drops.length < want) drops.push({ x: Math.random() * VW, y: Math.random() * VH, l: 10 + Math.random() * 16, v: 700 + Math.random() * 400 });
  drops.length = Math.min(drops.length, want);
  c.strokeStyle = 'rgba(200,195,185,0.35)'; c.lineWidth = 1.3; c.beginPath();
  const dt = 1 / 60;
  for (const d of drops) {
    if (!paused) { d.y += d.v * dt; d.x -= d.v * dt * 0.18; }
    if (d.y > ground + 30 || d.x < -20) { d.y = -20 - Math.random() * 100; d.x = Math.random() * (VW + 100); }
    c.moveTo(d.x, d.y); c.lineTo(d.x + d.l * 0.18, d.y - d.l);
  }
  c.stroke();
  c.strokeStyle = 'rgba(220,215,200,0.4)'; c.lineWidth = 1;
  for (let i = 0; i < 10 * rainK; i++) { const x = (fr(T * 3.7 + i * 0.618) * VW), y = ground + 4 + fr(i * 0.37) * 40; c.beginPath(); c.ellipse(x, y, 4 + fr(T * 5 + i) * 6, 1.5, 0, Math.PI, 0); c.stroke(); }
}
function drawPrompts(c) {
  const near = nearestHot();
  c.save(); c.translate(-cam, 0);
  for (const h of activeHots()) {
    if (h.x < cam - 40 || h.x > cam + VW + 40) continue;
    if (h === near) continue;
    const a = 0.35 + Math.sin(T * 3 + h.x) * 0.15;
    c.fillStyle = 'rgba(245,239,224,' + a + ')'; c.beginPath(); c.arc(h.x, h.y - 70, 5, 0, 7); c.fill();
  }
  if (near) {
    const icon = { eye: 'LOOK', talk: 'TALK', hand: 'USE', door: 'GO' }[near.icon] || 'LOOK';
    const label = icon + ' · ' + near.label;
    c.font = '16px "Special Elite", monospace'; const w = c.measureText(label).width + 28, x = near.x, y = near.y - 92 + Math.sin(T * 3) * 3;
    c.fillStyle = P.paper; c.strokeStyle = P.ink; c.lineWidth = 3;
    c.beginPath(); c.roundRect ? c.roundRect(x - w / 2, y - 16, w, 32, 8) : c.rect(x - w / 2, y - 16, w, 32); c.fill(); c.stroke();
    c.beginPath(); c.moveTo(x - 8, y + 16); c.lineTo(x, y + 27); c.lineTo(x + 8, y + 16); c.fill(); c.stroke();
    c.fillStyle = P.ink; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillText(label, x, y + 1);
  }
  c.restore();
}
function postFX(c) {
  c.drawImage(VG, 0, 0, VW, VH);
  if (!SET.fx) return;
  c.save();
  c.globalAlpha = 0.38; c.fillStyle = GRAIN[(T * 24 | 0) % 3]; c.translate((Math.random() * 192) | 0, (Math.random() * 192) | 0); c.fillRect(-192, -192, VW + 192, VH + 192);
  c.restore();
  if (Math.random() < 0.04) { c.fillStyle = 'rgba(0,0,0,' + (0.04 + Math.random() * 0.06) + ')'; c.fillRect(0, 0, VW, VH); }
  if (fr(T * 0.7) < 0.12) { const x = fr(T * 0.7 * 13.1) * VW; c.strokeStyle = 'rgba(230,225,210,0.25)'; c.lineWidth = 1; c.beginPath(); c.moveTo(x, 0); c.lineTo(x + 6, VH); c.stroke(); }
  if (Math.random() < 0.15) { c.fillStyle = 'rgba(10,8,6,0.5)'; c.beginPath(); c.arc(Math.random() * VW, Math.random() * VH, 1 + Math.random() * 2.5, 0, 7); c.fill(); }
}

/* ---------- loop ---------- */
let lastT = performance.now();
function frame(now) {
  const dt = Math.min(0.05, (now - lastT) / 1000); lastT = now; T += dt;
  BOIL = Math.floor(T * 8) % 3;
  const pad = pollPad();
  update(dt, pad);
  updateDialog();
  render();
  AU.update();
  requestAnimationFrame(frame);
}

/* ---------- start ---------- */
const GAME = {};
window.addEventListener('resize', () => { clearTimeout(window._rz); window._rz = setTimeout(layout, 120); });
document.addEventListener('visibilitychange', () => { if (document.hidden) { if (mode !== 'title' && mode !== 'end' && overlayStack.length === 0) openMenu(); try { speechSynthesis.pause(); } catch (e) {} if (AU.ctx) AU.ctx.suspend(); } else { try { speechSynthesis.resume(); } catch (e) {} if (AU.ctx) AU.ctx.resume(); } });
async function boot() {
  layout(); makeGrain(); TTS.init(); applySettings();
  try { await Promise.race([document.fonts.load('20px Limelight'), sleep(2500)]); await Promise.race([document.fonts.load('16px "Special Elite"'), sleep(1500)]); } catch (e) {}
  showTitle();
  requestAnimationFrame(frame);
  window.__rm = { F: () => F, ST, PROPS, jack, actors: () => actors, scene: () => scene, D, SAVE, GAME, runScript, startChapter, beginRun, goScene, getName, interact, advance, pick, FX, mode: () => mode, cam: () => cam };
}
boot();
