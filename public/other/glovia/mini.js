// mini.js: m.glovia, Glovia for on the go. The page is big Glovia's own (src/glo.js miniPage), so she is always the same one, with the same
// memory; this file puts three dots over it and lets nothing else in. First it finds out whose memory it is: the big app in this same
// browser, or a number typed over from the big app's settings (an app on an iPhone's home screen has a memory of its own).
const get = k => { try { return JSON.parse(localStorage.getItem('glovia.' + k)); } catch { return null; } }, put = (k, v) => localStorage.setItem('glovia.' + k, JSON.stringify(v));
const root = document.documentElement, still = matchMedia('(prefers-reduced-motion:reduce)').matches, okCode = c => /^[A-HJ-NP-Z2-9]{24}$/.test(c || '');
const box = document.createElement('div'); box.id = 'mini'; box.innerHTML = '<video id="miniv" playsinline muted autoplay hidden aria-label="What your camera shares with Glovia"></video><button id="minih" class="mb" aria-label="Glovia"></button><div class="three" aria-hidden="true"><i></i><i></i><i></i></div><div id="minit"><p class="me"></p><p class="her" aria-live="polite"></p><div id="miniu" hidden></div></div><p id="minisay" role="status"></p><img id="minip" alt="The photo you showed her" hidden>'
  + '<div id="minim" role="group" aria-label="Show or write"></div><div id="minic"></div><form id="miniw" hidden><input id="minix" aria-label="Write to Glovia" placeholder="Write to her" autocomplete="off" enterkeyhint="send"></form>'; document.body.append(box);
const $ = q => box.querySelector(q), dots = [...box.querySelectorAll('.three i')], sayEl = box.querySelector('#minisay'), GAP = 54;

/* ---------- the three dots ---------- */
// each one is a small spring. She talks: they hop on the low, middle and high of her voice. She listens: they swell with yours, from the middle out
const D = [0, 1, 2].map(i => ({ i, x: 0, y: 0, s: 1, a: .3, vx: 0, vy: 0, vs: 0 })), ease = (a, b, k) => a + (b - a) * k; let near = 0, lean = 0;
const CF = { size: 1, gap: 1, glow: 1, move: 1, shape: 'row' }, SHAPE = { row: [[-1, 0], [0, 0], [1, 0]], hill: [[-1, .32], [0, -.42], [1, .32]], stack: [[0, -1], [0, 0], [0, 1]], slope: [[-.8, .62], [0, 0], [.8, -.62]] };
function frame({ t, dt, lvl = 0, talking, on, state, bars, mb, mood }) {
  dt = Math.min(.04, dt || .016); near = ease(near, on ? 1 : 0, dt * 5); lean = ease(lean, on && mood == 'curious' ? 1 : 0, dt * 3); const n = bars?.length || 0, beat = mb ? Math.exp(-mb.p * 5) * (.4 + .6 * mb.e) : 0;
  for (const d of D) {
    const o = d.i - 1; let y = 0, x = 0, s = 1, a = 1;
    if (state == 'wait') { const w = Math.max(0, Math.sin(t * 5.2 - d.i * .85)); y = -w * 15; a = .45 + w * .55; }   // she is coming: one after the other
    else if (!on) { const w = .5 + .5 * Math.sin(t * 1.1 - d.i * .5); s = .74 + w * .05; a = .28 + w * .1; }   // asleep: small and dim, breathing
    else if (talking) {
      let v = lvl; if (n) { const from = [1, 5, 13][d.i], to = [5, 13, 30][d.i]; let q = 0, c = 0; for (let j = Math.floor(from * n / 64); j < to * n / 64; j++) { q += bars[j]; c++; } v = Math.min(1, q / Math.max(1, c) / 255 * [1.05, 1.2, 1.6][d.i]) * Math.min(1, .35 + lvl * 1.4); }
      y = -v * 46 + Math.sin(t * 2.1 + d.i * 2.1) * 2; s = 1 + v * .42; x = o * lvl * 9;
    } else { const w = Math.sin(t * 1.7 - Math.abs(o) * .9), v = Math.max(0, lvl - .04); s = 1 + w * .05 + v * (o ? .34 : .62); x = o * v * 13; a = .82 + v * .18; if (mood == 'caring') s += .12 * Math.exp(-((((t * .95) % 1) * 8) ** 2)); if (mood == 'amused') y = Math.sin(t * 9 + d.i * 1.3) * 3; }
    y *= CF.move; x *= CF.move; s = 1 + (s - 1) * (on ? CF.move : 1); y += lean * -o * 8 - beat * (d.i == (mb?.n || 0) % 3 ? 20 : 5); x += o * GAP * near * .06;
    const K = 210, C = 19; d.vx += ((x - d.x) * K - d.vx * C) * dt; d.vy += ((y - d.y) * K - d.vy * C) * dt; d.vs += ((s - d.s) * K - d.vs * C) * dt; d.x += d.vx * dt; d.y += d.vy * dt; d.s += d.vs * dt; d.a = ease(d.a, a, Math.min(1, dt * 7));
    const q = Math.max(-.16, Math.min(.16, Math.abs(d.vy) / 2600));   // a fast dot stretches a little, like a drop
    dots[d.i].style.transform = `translate(${(SHAPE[CF.shape][d.i][0] * GAP * CF.gap + d.x).toFixed(2)}px,${(SHAPE[CF.shape][d.i][1] * GAP * CF.gap + d.y).toFixed(2)}px) scale(${(CF.size * d.s * (1 - q)).toFixed(3)},${(CF.size * d.s * (1 + q)).toFixed(3)})`; dots[d.i].style.opacity = d.a.toFixed(3);
  }
}
let sayT = 0; const say = (x, ms) => { clearTimeout(sayT); sayEl.textContent = x; sayEl.classList.toggle('on', !!x); if (x && ms) sayT = setTimeout(() => sayEl.classList.remove('on'), ms); };
const hut = (() => { try { return parent !== window && parent.gloHut || null; } catch { return null; } })();   // error.online: she lives in the hut there. This page is then out of sight, and the hut shows her (public/error.online)
const mini = globalThis.gloMini = { hut, frame, tap: null, set(state, line) {   // only words when something is wrong
  box.dataset.s = state; $('#minih').setAttribute('aria-label', (state == 'on' ? 'Glovia is with you. Tap to pause her' : state == 'wait' ? 'Glovia is coming' : 'Glovia is paused. Tap to talk') + '. Hold, or arrow up, for camera, photo and writing'); if (state == 'off' && mini.video?.() && !/^One second/.test(line || '')) mini.cam(false);
  if (state == 'off') mini.card?.(null); say(state == 'off' && line && !/^(Tap (the dots|anywhere)|One second)/.test(line) ? line : ''); if (still) for (const d of dots) d.style.opacity = state == 'on' ? 1 : state == 'wait' ? .6 : .32;
} };

/* ---------- one tap: awake or paused. Hold: the three dots become three buttons ---------- */
const I = { eye: '<path d="M2 12s3.600-7 10-7 10 7 10 7-3.600 7-10 7S2 12 2 12z"/><circle cx="12" cy="12" r="3"/>', photo: '<rect x="3" y="5" width="18" height="15" rx="3"/><circle cx="8.500" cy="10" r="1.500"/><path d="M4 18l5-5 4 4 3-3 4 4"/>', pen: '<path d="M4 20l1-5L16 4l4 4L9 19z"/><path d="M14 6l4 4"/>', x: '<path d="M6 6l12 12M18 6L6 18"/>', turn: '<path d="M4 11a8 8 0 0 1 14-4l2 2M20 4v5h-5M20 13a8 8 0 0 1-14 4l-2-2M4 20v-5h5"/>', send: '<path d="M12 19V5M6 11l6-6 6 6"/>', loud: '<path d="M4 9v6h4l5 4V5L8 9z"/><path d="M16.500 9a4 4 0 0 1 0 6M19 6.500a8 8 0 0 1 0 11"/>', mute: '<path d="M4 9v6h4l5 4V5L8 9zM17 9l5 6M22 9l-5 6"/>' };
const btn = (icon, name, go, type = 'button', cls = '') => { const q = document.createElement('button'); q.type = type; q.className = 'mb ' + cls; q.setAttribute('aria-label', name); q.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true">${I[icon] || ''}</svg>`; if (go) q.onclick = e => { e.stopPropagation(); go(q); }; return q; }, face = (q, icon, name) => { q.querySelector('svg').innerHTML = I[icon]; q.setAttribute('aria-label', name); };
const where = m => { box.dataset.m = m; spot(); }, words = q => { const t = document.createElement('span'); t.textContent = q.dataset.t; q.append(t); return q; };   // where: '' | menu | cam | write
const main = $('#minih'); main.onclick = e => { e.stopPropagation(); if (held) { held = false; return; } if (box.dataset.m == 'menu') return where(''); mini.tap?.(); };
let hold = 0, held = false, px = 0, py = 0; const drop = () => { clearTimeout(hold); hold = 0; };
main.addEventListener('pointerdown', e => { held = false; px = e.clientX; py = e.clientY; drop(); if (mini.tap && !box.dataset.m) hold = setTimeout(() => { held = true; navigator.vibrate?.(12); where('menu'); }, 430); }); main.addEventListener('pointermove', e => { if (Math.hypot(e.clientX - px, e.clientY - py) > 14) drop(); }); for (const n of ['pointerup', 'pointercancel', 'pointerleave']) main.addEventListener(n, drop); box.addEventListener('contextmenu', e => { if (e.target.id != 'minix') e.preventDefault(); });
addEventListener('keydown', e => { if (!mini.tap) return; if (e.key == 'Escape') { if (box.dataset.m == 'set') mini.settings(false); else if (box.dataset.m == 'cam') mini.cam(false); else if (box.dataset.m == 'write') mini.write(false); else where(''); } else if (e.key == 'ArrowUp' && document.activeElement == main) { where('menu'); $('#minim button').focus(); } });
for (const [icon, name, t, go] of [['eye', 'Share your live camera with her', 'Live', () => mini.cam(true)], ['photo', 'Show her a photo', 'Photo', () => { where(''); mini.pick(); }], ['pen', 'Write to her', 'Write', () => mini.write(true)]]) { const q = btn(icon, name, go); q.dataset.t = t; $('#minim').append(words(q)); }
// the page fits above the keyboard, and the dots know where to be
const vv = globalThis.visualViewport; let P = { y: 0, k: 1 }; function spot() { const h = vv?.height || innerHeight; box.style.height = h + 'px'; box.style.top = (vv?.offsetTop || 0) + 'px'; } vv?.addEventListener('resize', spot); vv?.addEventListener('scroll', spot); spot();

/* ---------- her eyes: the live view ---------- */
const V = $('#miniv'); let st = null, side = 'environment', camRun = 0, camT = 0;
const camOff = () => { camRun++; clearTimeout(camT); st?.getTracks().forEach(t => t.stop()); st = null; V.srcObject = null; V.hidden = true; };
mini.video = () => st && !V.hidden ? V : null; mini.typing = false; mini.loud = false;
mini.cam = async on => {
  if (!on) { const was = !!st; camOff(); if (box.dataset.m == 'cam') where(''); if (was) mini.live(false); return; } if (box.dataset.m == 'write') mini.write(false);
  if (st) return; const me = ++camRun; where('cam'); if (await camOn(me)) mini.live(true);
};
async function camOn(me) {
  try { const s = await navigator.mediaDevices.getUserMedia({ video: { facingMode: { ideal: side }, width: { ideal: 1280 }, height: { ideal: 960 } } }); if (me != camRun) { s.getTracks().forEach(t => t.stop()); return false; } st = s; V.srcObject = s; V.hidden = false; await V.play(); V.classList.toggle('flip', (s.getVideoTracks()[0].getSettings?.().facingMode || side) == 'user'); s.getVideoTracks()[0].onended = () => mini.cam(false); clearTimeout(camT); camT = setTimeout(() => mini.cam(false), 30 * 6e4); return true; }
  catch (e) { console.warn('live', e); if (me == camRun) { camOff(); where(''); say(e?.name == 'NotAllowedError' ? 'The camera is not allowed. Your phone\'s settings can change that.' : 'The camera did not start.', 7000); } return false; }
}
$('#minic').append(btn('turn', 'Turn the camera around', async () => { side = side == 'user' ? 'environment' : 'user'; camOff(); where('cam'); await camOn(++camRun); }), btn('', 'Take a photo for her', async () => {
  if (!V.videoWidth) return; const c = document.createElement('canvas'); c.width = V.videoWidth; c.height = V.videoHeight; const x = c.getContext('2d'); x.drawImage(V, 0, 0); V.animate?.([{ opacity: .2 }, { opacity: 1 }], { duration: still ? 1 : 350 }); const f = await new Promise(r => c.toBlob(r, 'image/jpeg', .92)); mini.show(f); thumb(f); }, 'button', 'shut'), btn('x', 'Stop sharing', () => mini.cam(false)));
let thumbT = 0; function thumb(f) { const p = $('#minip'), u = URL.createObjectURL(f); p.src = u; p.hidden = false; clearTimeout(thumbT); thumbT = setTimeout(() => { p.hidden = true; URL.revokeObjectURL(u); }, 5000); }
document.addEventListener('visibilitychange', () => { if (document.visibilityState != 'visible' && st) mini.cam(false); });

/* ---------- writing ---------- */
const W = $('#miniw'), X = $('#minix'), her = $('#minit .her'), mine_ = $('#minit .me');
const snd = btn('mute', 'She answers in writing only. Tap to hear her too', () => { const on = !mini.loud || !!mini.quiet?.();   // what the button shows is what they hear: "only through earbuds" gives way when they press it themselves
  mini.loud = on; mini.out = on; if (on && mini.voiced?.()) { mini.hear(); mini.ear(); } else { mini.ear(); mini.type(true, on ? 'loud' : 'mute'); } });
mini.ear = () => { const on = mini.loud && !(mini.quiet?.() && !mini.out); face(snd, on ? 'loud' : 'mute', on ? 'She says it out loud too. Tap for writing only' : 'She answers in writing only. Tap to hear her too'); };
W.prepend(btn('x', 'Stop writing, talk again', () => mini.write(false)), snd); W.append(btn('send', 'Send', null, 'submit', 'go'));
mini.write = on => { if (on == (box.dataset.m == 'write')) return; if (on && st) mini.cam(false); W.hidden = !on; where(on ? 'write' : ''); her.textContent = mine_.textContent = ''; if (on) X.focus(); else X.blur(); mini.type(on); };
W.onsubmit = async e => { e.preventDefault(); const x = X.value.trim(); if (!x) return; X.value = ''; if (!await mini.send(x)) X.value ||= x; }; W.onclick = e => e.stopPropagation();
mini.read = on => { if (on) { if (box.dataset.read === undefined) { box.dataset.read = ''; her.textContent = 'No earbuds, so I am quiet. You can read me here.'; mine_.textContent = ''; say(''); } } else { delete box.dataset.read; if (box.dataset.m != 'write') her.textContent = mine_.textContent = ''; } };
mini.said = (me, x) => { if (box.dataset.m != 'write' && box.dataset.read === undefined) return; if (me) { mine_.textContent = x; her.textContent = ''; } else { her.textContent = x; $('#minit').scrollTop = 0; } U.hidden = me || !mini.thumb; for (const q of U.children) q.classList.remove('on'); };
const U = $('#miniu'); for (const [o, n, up] of [['👍', 'More like this', true], ['👎', 'Less like this', false]]) { const q = document.createElement('button'); q.type = 'button'; q.textContent = o; q.setAttribute('aria-label', n); q.onclick = e => { e.stopPropagation(); for (const z of U.children) z.classList.toggle('on', z == q); mini.nod(up); const x = her.textContent; setTimeout(() => mini.thumb?.(up, x), still ? 0 : 260); }; U.append(q); } mini.line = x => say(x, 7000);
mini.nod = up => { if (!still) for (const d of D) { if (up) setTimeout(() => { d.vy -= 420; d.vs += 3; }, d.i * 60); else { d.vx += 420; setTimeout(() => d.vx -= 760, 110); setTimeout(() => d.vx += 420, 230); } } };   // at once, before she has words: a hop for yes, a shake for no

/* ---------- how it looks, and the settings screen ---------- */
mini.look = c => { for (const k in CF) CF[k] = c[k] ?? (k == 'shape' ? 'row' : 1); if (!SHAPE[CF.shape]) CF.shape = 'row'; if (c.hue >= 0) { const f = n => { const k = (n + c.hue / 30) % 12, l = .74; return Math.round(255 * (l - (c.sat ?? .8) * (1 - l) * Math.max(-1, Math.min(k - 3, 9 - k, 1)))); }; box.style.setProperty('--tone', `${f(0)} ${f(8)} ${f(4)}`); } else box.style.removeProperty('--tone'); box.style.setProperty('--glow', CF.glow); box.style.setProperty('--words', (c.words_ ?? 20) + 'px'); if (c.side) side = c.side; if (!mini.out && box.dataset.m != 'write') mini.loud = !!c.aloud; mini.ear(); wordsOn = !!c.words; if (wordsOn) box.dataset.read ??= ''; else if (!quietNow) delete box.dataset.read; };
let wordsOn = false, quietNow = false; { const was = mini.read; mini.read = on => { quietNow = on; if (!on && wordsOn) { her.textContent = ''; return; } was(on); }; }
let kc = null; mini.card = e => { kc?.remove(); kc = e; if (e) { if (box.dataset.m == 'menu') where(''); box.append(e); box.dataset.k = ''; if (box.dataset.m != 'write') e.querySelector('.kb:not(.kx),input')?.focus({ preventScroll: true }); } else delete box.dataset.k; };
let sheet = null; mini.settings = async on => { if (!on) { sheet?.remove(); sheet = null; mini.redraw = null; mini.tried = null; mini.still?.(); return where(''); } if (sheet || !mini.set_) return; const m = await import('./miniset.js?1'); if (sheet) return; where('set'); sheet = m.panel(mini, () => mini.settings(false)); box.append(sheet); mini.redraw = sheet.redraw; sheet.querySelector('button').focus({ preventScroll: true }); };
I.sliders = '<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2"/><circle cx="9" cy="17" r="2"/>'; { const q = btn('sliders', 'Settings', () => mini.settings(true)); q.id = 'minig'; $('#minim').after(q); }
/* ---------- whose Glovia is it ---------- */
const load = async c => { const r = await fetch('/api/glo/data', { headers: { 'x-glo-code': c } }), j = await r.json(); return r.ok && j.data ? j : null; }, used = j => !!j && ((j.data.talks || []).length > 0 || (j.data.people || []).length > 0 || !!j.data.name?.x);
async function link() {
  const mine = get('code'); if (okCode(mine)) { if (get('mini')) return; try { if (used(await load(mine))) return void put('mini', 1); } catch { if ((get('data')?.talks || []).length) return; } }
  const f = document.createElement('form'); f.id = 'minif'; f.innerHTML = '<p>Open big Glovia: Settings, App, m.glovia. Type the number you see there.</p><input id="minin" inputmode="numeric" autocomplete="one-time-code" maxlength="9" placeholder="0000 0000" aria-label="The number from big Glovia"><p role="status"></p>'; box.append(f);
  const inp = f.querySelector('input'), st = f.querySelector('[role=status]'); let busy = false, go = t => { if (root.dataset.mini != 'link') return; requestAnimationFrame(go); frame({ t: t / 1000, dt: .016, state: busy ? 'wait' : 'off' }); }; if (!still) requestAnimationFrame(go);
  await new Promise(done => {
    const send = async () => {
      const n = inp.value.replace(/\D/g, ''); if (n.length != 8 || busy) return; busy = true; inp.disabled = true; st.textContent = '';
      try {
        const r = await fetch('/api/glo/pair', { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ n }) }), j = await r.json(); if (!r.ok) throw j; const d = await load(j.code).catch(() => null);
        for (const k of Object.keys(localStorage)) if (k.startsWith('glovia.')) localStorage.removeItem(k); put('code', j.code); put('mini', 1); const p = d?.data.prefs?.find(q => q.id == 'opt' && !q.del);
        put('opt', { ...p?.o, met: true, loc: true }); if (p) put('optat', p.at); if (d) { put('data', d.data); put('base', d.at); } f.remove(); done(); return;
      } catch (e) { st.textContent = e?.error || 'No connection. Try again.'; inp.disabled = false; inp.value = ''; inp.focus(); } busy = false;
    };
    inp.oninput = () => { const n = inp.value.replace(/\D/g, '').slice(0, 8); inp.value = n.length > 4 ? n.slice(0, 4) + ' ' + n.slice(4) : n; send(); }; f.onsubmit = e => { e.preventDefault(); send(); };
  });
}
await link(); { const o = get('opt') || {}; if (!o.met) put('opt', { loc: true, ...o, met: true }); }
root.dataset.mini = 'on'; mini.set('wait'); if (!get('minihi')) { put('minihi', 1); setTimeout(() => say('Tap: she pauses or wakes up. Hold: camera, photo or writing.', 11000), 1500); }
// now big Glovia's own scripts, in their own order
for (const s of document.querySelectorAll('script[type="text/x-later"]')) await new Promise(ok => { const q = document.createElement('script'), src = s.getAttribute('src'); if (s.dataset.was) q.type = s.dataset.was; if (src) { q.src = src; q.onload = ok; q.onerror = () => { say('I can\'t load. Check your internet and open me again.'); ok(); }; } else { q.textContent = s.textContent; setTimeout(ok, 0); } document.body.append(q); });
