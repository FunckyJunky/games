// app.js: Glovia's page. brain.js knows, voice.js (ElevenLabs) talks, this shows it and keeps the three together.
{
const AGENT = 'agent_4701mapmymjbfda8gbejy671zdnv';   // only answers pages on error.blue (its allowlist), 40 talks a day, one at a time
const VOICES = [['HHgUYJWWgtxj4ev19y6l', 'Irish, warm and confident'], ['cMnMwhoOlFYOQDBWBwU1', 'Irish, young and playful'], ['63T2Z5X6a8FKjTpmpqjH', 'Irish, neutral and clear'], ['iEbJsqzb6jw8MYxZ2xca', 'American, warm and funny'], ['PPzYpIqttlTYA83688JI', 'Old pirate sailor, full of jokes']];
const PIRATE = VOICES.at(-1)[0], sailor = () => opt.voice == PIRATE, SAILOR = Glo.SAILOR, ahoy = () => b.ahoy();   // the old sailor is somebody else, not only another voice (brain.js)
const KINDS = ['home', 'work', 'sport', 'shop', 'food', 'friends', 'family', 'nature', 'travel', 'other'];
const { Brain, merge, empty, live, dist, dayId, hm, long, dayName, norm, AREAS } = Glo, $ = i => document.getElementById(i), MIN = 6e4;
const el = (t, c, s) => { const e = document.createElement(t); if (c) e.className = c; if (s != null) e.textContent = s; return e; };
const ico = (n, c) => { const e = document.createElementNS('http://www.w3.org/2000/svg', 'svg'), u = document.createElementNS('http://www.w3.org/2000/svg', 'use'); e.setAttribute('class', c || 'i'); e.setAttribute('aria-hidden', 'true'); u.setAttribute('href', '#i-' + n); e.append(u); return e; }, face = (b, n, t) => b.replaceChildren(ico(n), el('span', '', t));   // a button's icon and words
const get = (k, d) => { try { return JSON.parse(localStorage.getItem('glovia.' + k)) ?? d; } catch { return d; } }, put = (k, v) => { try { localStorage.setItem('glovia.' + k, JSON.stringify(v)); return true; } catch { return false; } };
const newCode = () => { const A = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'; return [...crypto.getRandomValues(new Uint8Array(24))].map(x => A[x % 32]).join(''); };   // 32 letters: every one equally likely
let code = get('code', ''); if (!/^[A-HJ-NP-Z2-9]{24}$/.test(code)) put('code', code = newCode());
let opt = { voice: VOICES[0][0], loc: false, met: false, ...get('opt', {}) }, b = new Brain(get('data', null)), base = get('base', 0), dirty = get('dirty', false), saved = '';
b.wx = get('wx', null); if (b.wx && Date.now() - b.wx.t > 36e5) b.wx = null;

/* ---------- keeping it: this device first, then the site ---------- */
let pushT = 0, busy = false, seen = 0;
const api = (p, o = {}) => fetch('/api/glo/' + p, { ...o, headers: { 'x-glo-code': code, ...(o.body ? { 'content-type': 'application/json' } : {}) } });
function keep(now) { dirty = true; put('data', b.S); put('dirty', true); clearTimeout(pushT); pushT = setTimeout(push, now ? 50 : 4000); }
const note = s => { saved = s; $('sync').textContent = s; };
function adopt(data) { b.S = merge(b.S, data); put('data', b.S); }
async function push() {
  if (busy) return void (pushT = setTimeout(push, 3000)); if (!dirty) return; busy = true;
  try {
    for (let i = 0; i < 4; i++) {
      dirty = false; const r = await api('data', { method: 'PUT', body: JSON.stringify({ data: b.S, base, seen }) }), j = await r.json();
      if (r.ok) { base = j.at; seen = 0; put('base', base); put('dirty', dirty); note(`Saved on error.blue at ${hm(Date.now())}.`); break; }
      dirty = true; if (r.status != 409) throw 0;
      if (!j.data && base) { wipe(); note('This code was erased on another device, so it is empty here too.'); break; }
      adopt(j.data); base = j.at; put('base', base);
    }
  } catch { dirty = true; note('Kept on this device. It goes to error.blue when there is internet.'); clearTimeout(pushT); pushT = setTimeout(push, 45000); }
  busy = false; draw();
}
const pull = () => { pull.t = Date.now(); return pull.now = pullData(); };   // pull.now: the last look, so a talk can wait for it
async function pullData() {
  try {
    const r = await api('data'), j = await r.json(); if (!r.ok) throw 0;
    if (!j.data && base) { wipe(); note('This code was erased on another device, so it is empty here too.'); return; }
    if (j.data) adopt(j.data); base = j.at; put('base', base); note('Up to date with error.blue.');
    if (j.pings?.length) { const n = b.pings(j.pings); seen = j.pings.at(-1).t; if (n) names(); dirty = true; }
    if (dirty || !j.data) { dirty = true; push(); } draw();
  } catch { note('No connection with error.blue now. Everything is kept on this device.'); }
}
function wipe() { linked = null; $('linkbox').hidden = true; talk = []; if (state != 'off') stop('Tap the dots to talk.'); b = new Brain();   // a talk that is still going is forgotten too
  base = 0; dirty = false; seen = 0; for (const k of ['data', 'base', 'dirty', 'pend', 'use', 'last', 'news']) try { localStorage.removeItem('glovia.' + k); } catch {} pend = []; draw(); }

/* ---------- where: position, street names, weather ---------- */
let watch = 0, locErr = '', nameBusy = false;
async function names() {   // ask what the unnamed spots are called, one at a time
  if (nameBusy) return; nameBusy = true;
  try { for (const p of live(b.S.places).filter(p => !p.geo).slice(0, 8)) { const r = await api(`where?la=${p.la}&lo=${p.lo}`), j = await r.json(); if (!j.ok) break; const { ok, error, ...geo } = j; p.geo = geo; p.at = Date.now(); keep(); draw(); await new Promise(r => setTimeout(r, 1200)); } } catch {}
  nameBusy = false;
}
const WX = c => c == 0 ? 'clear' : c < 3 ? 'some clouds' : c == 3 ? 'cloudy' : c < 50 ? 'fog' : c < 58 ? 'drizzle' : c < 68 ? 'rain' : c < 78 ? 'snow' : c < 83 ? 'rain showers' : c < 87 ? 'snow showers' : 'thunderstorm';
const wxIcon = w => /snow/.test(w.x) ? 'snow' : /thunder/.test(w.x) ? 'storm' : /rain|drizzle/.test(w.x) ? 'rain' : w.x == 'fog' ? 'fog' : w.x == 'clear' ? w.day ? 'sun' : 'moon' : 'cloud';
async function weather() {
  const f = b.fix; if (!f || (b.wx && Date.now() - b.wx.t < 20 * MIN && dist(b.wx, f) < 15000)) return;
  try { const j = await (await fetch(`https://api.open-meteo.com/v1/forecast?latitude=${f.la.toFixed(2)}&longitude=${f.lo.toFixed(2)}&current=temperature_2m,weather_code,is_day`)).json(), c = j.current; b.wx = { t: Date.now(), la: f.la, lo: f.lo, x: WX(c.weather_code), c: Math.round(c.temperature_2m), day: c.is_day }; put('wx', b.wx); draw(); } catch {}
}
function onPos(g) {
  const c = g.coords, f = { t: Date.now(), la: c.latitude, lo: c.longitude, ac: c.accuracy, sp: c.speed }; locErr = '';
  const first = !b.fix, n = b.S.visits.length, r = b.feed(f); weather();
  if (r) { names(); keep(); arrived(r, first); } else if (Date.now() - (onPos.k || 0) > MIN) { onPos.k = Date.now(); keep(); }
  here(); if (!$('placesv').hidden) me(); if (r || n != b.S.visits.length) draw();
}
function arrived(r, first) {
  const p = r.arrived, l = b.label(p); ripple(); feel('curious', 6);
  if (state == 'on') app(r.fresh ? `they are at a place you have never seen before: ${l}. Ask what it is.` : `they just arrived at ${l}.`);
  else if (state == 'off' && !first) $('said').textContent = r.fresh || !p.name ? "This place is new to me. Where are we?" : `${p.name}. What are you doing here today?`;
}
function locate(on) {
  if (watch) navigator.geolocation.clearWatch(watch); watch = 0; if (!on || !navigator.geolocation) return here();
  watch = navigator.geolocation.watchPosition(onPos, e => { locErr = e.code == 1 ? 'No permission for location' : ''; if (e.code == 1) { opt.loc = false; } here(); }, { enableHighAccuracy: true, maximumAge: 10000, timeout: 30000 });
}
setInterval(() => { if (document.visibilityState == 'visible' && b.fix && !b.way && Date.now() - b.fix.t < 4 * MIN) { const r = b.feed({ ...b.fix, t: Date.now(), sp: 0 }); if (r) { names(); arrived(r); draw(); } keep(); here(); } }, MIN / 2);   // standing still sends no new positions
function here() {
  const h = b.here(), row = (n, t) => { const r = el('span'); r.append(ico(n), el('b', '', t)); return r; }, R = [];
  // short: a name, else the street without the city
  R.push(h.p ? row(KINDS.includes(h.p.kind) && h.p.name ? h.p.kind : 'pin', h.p.name || h.p.geo?.name || h.p.geo?.street || h.p.geo?.city || 'New place') : h.way ? row('go', 'On the move') : h.spot ? row('pin', 'New place') : row(opt.loc ? 'pin' : 'nopin', opt.loc ? 'Looking for you' : locErr || 'Location is off'));
  if (b.wx && (h.p || h.way || h.spot)) R.push(row(wxIcon(b.wx), `${b.wx.c}°`)); if (eyes.on && Date.now() - eyes.t < 3 * MIN) R.push(row('eye', 'Camera on')); $('where').replaceChildren(...R);
  const hr = new Date().getHours(); $('talkv').classList.toggle('night', b.wx ? !b.wx.day : hr >= 21 || hr < 7);
}

/* ---------- her eyes: the little camera (micro.oco, src/micro.js), when it is on ---------- */
const oco = { get key() { try { return localStorage.getItem('oco.key') || ''; } catch { return ''; } }, set key(v) { try { v ? localStorage.setItem('oco.key', v) : localStorage.removeItem('oco.key'); } catch {} } };   // the same login as error.blue/micro.oco in this browser
let eyes = { on: false, t: 0 }, eyeBusy = null;
// one look: sign in, is the camera there, a picture, in words. {on, text, e: '' | 'login' | 'off' | 'wait' | 'limit' | 'fail'}
function eye(want, pass) {
  if (eyeBusy) return eyeBusy;
  return eyeBusy = new Promise(done => {
    if (!oco.key && !pass) return done({ on: false, e: 'login' }); let asked = false, on = false; const w = new WebSocket(`${location.protocol == 'https:' ? 'wss' : 'ws'}://${location.host}/api/micro/ws?role=page`), tx = o => { try { w.send(JSON.stringify(o)); } catch {} };
    const fin = r => { clearTimeout(T); tx({ t: 'watch', on: 0 }); try { w.close(); } catch {} eyes = { on: r.on, t: Date.now(), bat: r.bat }; done(r); }, T = setTimeout(() => fin({ on, e: 'fail' }), 24000);
    w.onopen = () => tx(pass ? { t: 'auth', code: pass } : { t: 'auth', key: oco.key }); w.onerror = () => fin({ on: false, e: 'fail' }); w.onclose = () => fin({ on, e: 'fail' });
    w.onmessage = e => {
      if (typeof e.data != 'string') return tx({ t: 'a' }); let m; try { m = JSON.parse(e.data); } catch { return; }
      if (m.t == 'in') { oco.key = m.key; tx({ t: 'watch', on: want ? 1 : 0 }); if (!want) setTimeout(() => fin({ on, e: on ? '' : 'off', bat: eyes.bat }), 900); }
      else if (m.t == 'no') { if (m.e == 'key') oco.key = ''; fin({ on: false, e: m.wait ? 'wait' : 'login' }); }
      else if (m.t == 'dev') { on = !!m.on; eyes.bat = m.bat; if (want && !on) fin({ on: false, e: 'off' }); else if (want && !asked) { asked = true; setTimeout(() => tx({ t: 'ask' }), 1400); } }
      else if (m.t == 'said' && asked) fin({ on: true, text: m.text || '', e: m.text ? '' : m.e == 'limit' ? 'limit' : 'fail' });
    };
  }).finally(() => { eyeBusy = null; here(); draw(); });
}
const eyeWords = { login: 'The camera is not connected in this app. They can do that in Setup.', off: 'The camera is off or not on the internet.', wait: 'Too many wrong codes. Wait a while.', limit: 'The camera had enough questions for today.', fail: 'The camera did not answer in time.', nomic: 'The camera needs its new program first: put it on USB and open error.blue/xiao.' };
async function lookCamera() { const r = await eye(true); return r.text ? `The picture shows (described by a simple program, it can be wrong): ${r.text}` : 'You could not see anything. ' + (eyeWords[r.e] || ''); }

// eight seconds through the camera's microphone: words (Whisper, /api/stt; the sound isn't kept) and how loud it is
let earBusy = null;
function ear(secs = 8) {
  return earBusy ||= new Promise(done => {
    if (!oco.key) return done({ e: 'login' }); const parts = [], lv = [], w = new WebSocket(`${location.protocol == 'https:' ? 'wss' : 'ws'}://${location.host}/api/micro/ws?role=page`), tx = o => { try { w.send(JSON.stringify(o)); } catch {} }; let over = false; w.binaryType = 'arraybuffer';
    const fin = r => { if (over) return; over = true; clearTimeout(T); tx({ t: 'ear', on: 0 }); try { w.close(); } catch {} done(r); }, T = setTimeout(() => fin(parts.length > 3 ? { parts, lv } : { e: 'fail' }), secs * 1000 + 9000);
    w.onopen = () => tx({ t: 'auth', key: oco.key }); w.onerror = w.onclose = () => fin({ e: 'fail' });
    w.onmessage = e => {
      if (typeof e.data != 'string') { if (OcoEar.is(e.data)) { parts.push(OcoEar.pcm(e.data)); lv.push(OcoEar.level(e.data)); if (parts.length >= secs * 4) fin({ parts, lv }); } return; } let m; try { m = JSON.parse(e.data); } catch { return; }
      if (m.t == 'no') { if (m.e == 'key') oco.key = ''; fin({ e: m.wait ? 'wait' : 'login' }); } else if (m.t == 'dev') { eyes = { on: !!m.on, t: Date.now(), bat: m.bat, mic: m.mic }; if (!m.on) fin({ e: 'off' }); else if (!m.mic) fin({ e: 'nomic' }); else if (!parts.length) tx({ t: 'ear', on: 1 }); }
    };
  }).then(async r => {
    if (r.e) return r; const l = r.lv.slice().sort((a, b) => a - b), mid = l[l.length >> 1], top = l.at(-2) ?? l.at(-1), loud = top > 3000 ? 'loud' : top > 500 ? 'clear sound' : top > 120 ? 'soft sound' : 'almost silent', steady = mid > top * .6 && top > 120 ? ', steady the whole time' : '';
    try { const q = await fetch('/api/stt?id=GLOVIA', { method: 'POST', body: OcoEar.wav(r.parts) }), j = await q.json(); return { loud: loud + steady, text: j.text || '', e: q.ok ? '' : 'stt' }; } catch { return { loud: loud + steady, text: '', e: 'stt' }; }
  }).finally(() => { earBusy = null; here(); draw(); });
}
async function listenRoom() { const r = await ear(); return r.loud ? `You listened to the room for 8 seconds through the camera. ${r.text ? `Words you heard (written down by a program, it can be wrong; part of it can be you or them talking to you): "${r.text.slice(0, 600)}"` : r.e == 'stt' ? 'The words could not be written down just now.' : 'No clear words.'} How loud: ${r.loud} (a rough guess).` : 'You could not hear anything. ' + (eyeWords[r.e] || ''); }

/* ---------- talking ---------- */
let conv = null, state = 'off', mode = 'listening', muted = false, run = 0, talk = [], t0 = 0, typed = false, wake = null, pend = get('pend', []);
const eyeNow = () => oco.key ? eyes.on ? ' Your camera is on: look_camera to see, listen_room to hear the room.' : ' Your camera eye is off right now.' : ' You have no camera eye here.';
const app = s => { try { conv.sendUserMessage(`(app: ${s})`); } catch {} };
const tools = {
  remember: ({ fact, area }) => { const r = b.remember(fact, area); keep(); draw(); return r; },
  log_moment: ({ doing }) => { const r = b.moment(doing); keep(); draw(); return r; },
  name_place: ({ name, kind }) => { const r = b.namePlace(name, KINDS.includes(kind) ? kind : ''); keep(); names(); draw(); here(); return r; },
  save_person: ({ name, relation, note }) => { const r = b.person(name, relation, note); keep(); draw(); return r; },
  remind_me: ({ what, at, in_minutes, repeat }) => { const n = b.S.reminders.length, r = b.remind(what, at, in_minutes, repeat); if (b.S.reminders.length > n) { keep(true); draw(); if (!(opt.bell == 'all' || opt.bell == 'reminders')) return r + ' But notifications are off on this phone, so it only works while the app is open. Tell them to turn them on in Setup.'; } return r; },
  recall: ({ query }) => b.recall(String(query ?? '')),
  forget: ({ what }) => { const r = b.forget(String(what ?? '')); keep(true); draw(); return r; },
  look_around: async () => { await weather(); return b.now() + eyeNow(); },
  look_camera: lookCamera,
  listen_room: listenRoom
};
function say(me, s) {
  s = String(s ?? ''); if (!me) { hearTone(s); s = EL.stripAudioTags(s); } s = s.trim(); if (!s || /^\(app:/.test(s)) return;
  talk.push((me ? 'Them: ' : 'Glovia: ') + s); thread = [...thread, (me ? 'Them: ' : 'You: ') + s.slice(0, 500)].slice(-16); put('last', { t: Date.now(), who: opt.voice, l: thread }); if (!me) $('said').textContent = s; else if (typed) $('said').textContent = '...';
}
function set(s, line) {
  state = s; $('sky').setAttribute('aria-label', s == 'off' ? 'Talk to Glovia' : 'Pause Glovia'); $('sayf').hidden = !(s == 'on' && typed);
  if (s == 'off') { conv = null; muted = false; wake?.release?.().catch(() => {}); wake = null; } if (line) $('said').textContent = line;
}
const noMic = e => /NotAllowed|Permission denied|NotFound|Requested device/i.test((e?.name || '') + (e?.message || e || ''));
const why = e => /quota|limit|credit|concurren/i.test(String(e?.message || e || '')) ? "My talking time is used up for now. Try again later, or check your ElevenLabs plan." : "I can't reach my voice right now. Check your internet, then tap the dots.";
// Browsers may keep sound off until the first touch: remember every sound engine and wake it on a touch.
const engines = []; if (window.AudioContext) window.AudioContext = class extends window.AudioContext { constructor(...a) { super(...a); engines.push(this); } };
addEventListener('pointerdown', () => { for (const a of engines) if (a.state == 'suspended') a.resume().catch(() => {}); }, true);
async function soundOk() { const a = new AudioContext(); try { await Promise.race([a.resume(), new Promise(r => setTimeout(r, 500))]); return a.state == 'running'; } finally { engines.splice(engines.indexOf(a), 1); a.close().catch(() => {}); } }
// what Claude made for them in other chats: the site's own list of changes. Read when the page opens and every few minutes while they talk
let news = get('news', []), newsT = 0;
async function readNews() { if (opt.news === false || Date.now() - newsT < 4 * MIN) return; newsT = Date.now(); try { const j = await (await api('projects')).json(); if (!j.items?.length) return; const top = news[0]?.t || 0, fresh = j.items.filter(x => x.t > top); news = j.items; put('news', news); if (top && fresh.length && state == 'on') conv.sendContextualUpdate('New from their projects, just now: ' + fresh.slice(0, 4).map(x => x.x).join(' | ')); } catch { newsT = 0; } }
const projects = () => { const x = opt.news === false ? '' : b.projectsText(news); return x ? `\n\nTHEIR PROJECTS (made with Claude in other chats, newest first)\n${x}` : ''; };
setInterval(() => { if (document.visibilityState == 'visible') readNews(); }, 5 * MIN);
// a notification of hers was tapped: the talk starts with those words
let tapped = ''; const takeHi = () => { const x = tapped; tapped = ''; return x; };
const readHash = () => { const m = /^#hi=(.+)/.exec(location.hash); if (m) { try { tapped = decodeURIComponent(m[1]).slice(0, 260); } catch {} history.replaceState(null, '', location.pathname); } }; readHash();
navigator.serviceWorker?.addEventListener('message', e => { const x = String(e.data?.hi || '').slice(0, 260); if (!x) return; show('talkv'); if (state == 'on') return app(`they tapped your notification: "${x}". Go on from there.`); tapped = x; if (state == 'wait') stop('One second.'); begin(true); });
// a reminder that comes due during a talk: she says it herself
let dueT = Date.now(); setInterval(() => { const now = Date.now(); if (state == 'on') for (const { r, t } of b.upcoming(dueT)) if (t <= now) app(`it is time for a reminder they asked for: "${r.x}". Tell them now, in one sentence.`); dueT = now; }, 4e3);
// notifications: off, only reminders, or also a message from her now and then (src/glo_bell.js)
const bellPost = o => api('bell', { method: 'POST', body: JSON.stringify(o) }).then(r => r.json()), who_ = () => sailor() ? 'sailor' : 'glovia', zone = () => Intl.DateTimeFormat().resolvedOptions().timeZone;
const canPush = () => 'serviceWorker' in navigator && 'PushManager' in window && 'Notification' in window;
async function setBell(mode) {
  const say_ = x => { $('bellst').textContent = x; }; let ok = false;
  try {
    if (mode == 'off') { const s = await (await navigator.serviceWorker?.getRegistration('/other/glovia/'))?.pushManager?.getSubscription(); if (s) { await bellPost({ op: 'unsub', endpoint: s.endpoint }); await s.unsubscribe(); } opt.bell = 'off'; saveOpt(); say_('No notifications on this phone.'); ok = true; }
    else {
      if (!canPush()) return say_('First put Glovia on your home screen (Share, Add to Home Screen) and open her from there. Then it works.');
      if (await Notification.requestPermission() != 'granted') return say_('Your phone does not allow it. Turn on notifications for Glovia in the settings of your phone.');
      say_('One second.'); const reg = await navigator.serviceWorker.register('sw.js', { scope: '/other/glovia/' }); await navigator.serviceWorker.ready; const key = (await (await fetch('/api/push')).json()).key, raw = atob(key.replace(/-/g, '+').replace(/_/g, '/').padEnd(Math.ceil(key.length / 4) * 4, '='));
      const sub = await reg.pushManager.getSubscription() || await reg.pushManager.subscribe({ userVisibleOnly: true, applicationServerKey: Uint8Array.from(raw, c => c.charCodeAt(0)) }); dirty = true; await push();
      const r = await bellPost({ op: 'set', mode, who: who_(), tz: zone(), sub: sub.toJSON() }); if (!r.ok) throw 0; opt.bell = mode; saveOpt(); say_(mode == 'all' ? 'On. She writes twice a day at most, between 10 and 21.' : 'On, for reminders only.'); ok = true;
    }
  } catch (e) { console.warn('bell', e); say_('That did not work. Check your internet and try again.'); } finally { if (!ok) $('bell').value = opt.bell || 'off'; $('belltry').hidden = !(opt.bell == 'all' || opt.bell == 'reminders'); }
}
// back within a short while: no greeting, the talk goes on. The last lines stay on this device for that
const SOON = 45 * MIN, lastTalk = () => { const l = get('last', null); return l && l.who == opt.voice && Date.now() - l.t < SOON && l.l.some(x => x.startsWith('Them: ')) ? l : null; };
let thread = [];
async function start(asText, auto, tale) {   // auto: started by opening the app, not by a touch
  let mic = null; const drop = () => { mic?.getTracks().forEach(t => t.stop()); mic = null; }, me = ++run, hi = tale ? '' : takeHi(), back = tale ? null : lastTalk(); typed = asText; talk = []; thread = back ? back.l : []; set('wait', 'One second.');
  try {
    if (!asText) { if (!navigator.mediaDevices?.getUserMedia) throw { name: 'NotAllowedError' }; mic = await navigator.mediaDevices.getUserMedia({ audio: true }); if (me != run) return drop();
      if (auto && !await soundOk()) { drop(); if (me == run) set('off', tale ? 'Tap the dots to talk.' : 'Tap anywhere and I start talking.'); if (!tale) addEventListener('click', () => { if (state == 'off') start(false); }, { once: true, capture: true }); return; }
      if (!auto) drop(); }   // when auto, the open microphone is what lets an iPhone play sound: keep it until she is connected
    const first = tale ? tale.first : hi ? '[happy] ' + hi : back ? '' : sailor() ? ahoy() : b.hello(), ago = back && Glo.long(Date.now() - back.t);
    // first what came in from elsewhere: another device, or a chat in Claude. A second and a half at most
    if (!busy) await Promise.race([Promise.all([Date.now() - (pull.t || 0) < 20e3 ? pull.now : pull(), news.length ? readNews() && 0 : readNews()]), new Promise(r => setTimeout(r, 1500))]).catch(() => {}); if (me != run) return drop();
    const c = await EL.Conversation.startSession({ agentId: AGENT, connectionType: 'websocket', ...(asText ? { textOnly: true } : {}), clientTools: tools,
      overrides: { agent: { firstMessage: first }, tts: { voiceId: opt.voice }, ...(asText ? { conversation: { textOnly: true } } : {}) },
      dynamicVariables: { now: (sailor() ? SAILOR + '\n' : '') + b.now() + eyeNow() + (tale ? ' You are just telling them the story of a day in their journal, while a film of it plays. When you are done, they may want to talk about it.' : '') + (back ? ` You were in the middle of a talk, ${ago} ago, and they are back now. Go on with it as if there was no break: no greeting, no "welcome back", no asking again what they already told you. The talk so far:\n${back.l.join('\n')}` : '') + (hi ? ' You sent them a notification with exactly your first words, and they tapped it. That is what the talk starts with.' : ''), about: b.about(), places: b.placesText(), recent: b.recent(), insights: b.insights() + projects() },
      onMessage: m => { const me_ = (m.role ?? m.source) == 'user'; say(me_, m.message); if (tale && !me_) tale.text(m.message); }, onModeChange: m => { mode = m.mode; tale?.mode(mode); }, ...(tale ? { onAudioAlignment: a => tale.letters(a) } : {}),
      onDisconnect: d => { if (me == run && state != 'off') { const bad = d?.reason == 'error'; end(bad ? why(d.message) : 'Tap the dots when you want to talk.'); } }, onError: m => console.warn('glovia', m) });
    drop(); if (me != run) return void c.endSession(); conv = c; if (tale) { if (!asText) c.setMicMuted(muted = true); tale.ready(c, asText); } if (back && !hi) c.sendUserMessage(`(app: they are back after ${ago}. Do not greet them. In one short sentence, go on with what you two were talking about: come back to the last thing they said, or to your own question that is still open.)`); if (document.visibilityState != 'visible') away(); t0 = Date.now(); set('on'); ripple(); if (asText && !tale) { $('sayt').focus(); if (!talk.length && first) say(false, first); } if (oco.key && !tale) eye(true).then(r => { if (me == run && state == 'on') c.sendContextualUpdate(r.text ? `Your camera eye is on. You just saw (described by a simple program, it can be wrong): ${r.text} Mention it only if it fits.` : `Your camera eye: ${eyeWords[r.e] || 'nothing to see.'}`); }).catch(() => {}); navigator.wakeLock?.request('screen').then(w => { if (state == 'on') wake = w; else w.release(); }).catch(() => {}); return true;
  } catch (e) { drop(); if (me != run) return; if (!asText && !tale && noMic(e)) { $('sayt').placeholder = `No microphone. Type to ${sailor() ? 'Barnaby' : 'Glovia'}`; return start(true, auto); } set('off', why(e)); }
}
function end(line) {
  const m = Math.max(1, Math.round((Date.now() - t0) / MIN)), said = talk.some(x => x.startsWith('Them: ')); run++; set('off', line);
  if (!typed) { const k = dayId(Date.now()).slice(0, 7), u = get('use', {}); put('use', { k, m: (u.k == k ? u.m : 0) + (Date.now() - t0) / MIN }); }
  if (said) { const t = Date.now(); b.S.talks.push({ id: t.toString(36), t, m, at: t }); pend.push({ d: dayId(t0), x: talk.join('\n').slice(-12000) }); pend = pend.slice(-5); put('pend', pend); keep(); think(); } draw();
}
let thinking = false;
async function think() {   // after a talk: what she learned, who came up, and the journal of that day. Later also days that passed without a talk
  if (thinking) return; thinking = true; const gave = new Set(), B = b;
  try { for (let n = 0; n < 8; n++) {
    const q = pend[0], t = q ? q.x || String(q) : '', k = q ? q.d || dayId(Date.now()) : b.unwritten(); if (!k || (!q && gave.has(k))) break; if (!q) gave.add(k);
    const r = await api('think', { method: 'POST', body: JSON.stringify({ talk: t, about: b.about(), places: b.placesText(), recent: b.recent(21, Date.now(), 7000), now: b.now(), day: `${k} (${dayName(b.bounds(k)[0], Date.now())})`, events: b.dayText(k), journal: live(b.S.days).find(x => x.id == k)?.x || '' }) });
    if (!r.ok) break; const j = await r.json(); if (b != B) break; b.learn(j, Date.now(), k); keep(); if (q) { pend.shift(); put('pend', pend); } draw();
  } } catch {}
  thinking = false;
}
// No buttons: she starts when the app opens and stops when it closes. A tap on the dots pauses her or wakes her.
const stop = line => { const c = conv; if (state == 'on') end(line); else { run++; set('off', line); } c?.endSession(); };
const begin = auto => { if (state == 'off' && opt.met && document.visibilityState == 'visible') start(!!opt.quiet, auto); };
$('sky').onclick = e => { e.stopPropagation(); state == 'off' ? begin(false) : stop('Paused. Tap the dots to talk.'); };
$('sky').onkeydown = e => { if (e.key == 'Enter' || e.key == ' ') { e.preventDefault(); $('sky').click(); } };
let left = 0, leftT = 0; const GRACE = 15e3;   // a quick look at another app keeps the talk, with her microphone off
function away() { if (film) shut(); if (state != 'on') { if (state == 'wait') stop('Tap the dots to talk.'); return; } left = Date.now(); if (!typed) conv.setMicMuted(muted = true); clearTimeout(leftT); leftT = setTimeout(() => stop('Tap the dots to talk.'), GRACE); }
function returned() { clearTimeout(leftT); if (state == 'on' && left) { if (Date.now() - left < GRACE) { if (!typed) conv.setMicMuted(muted = false); } else stop('One second.'); } left = 0; begin(true); }
addEventListener('pagehide', () => { if (state != 'off') stop('Tap the dots to talk.'); });
$('quiet').checked = !!opt.quiet; $('quiet').onchange = () => { opt.quiet = $('quiet').checked; saveOpt(); if (state != 'off') stop('One second.'); begin(false); };
$('bell').value = opt.bell || 'off'; $('bell').onchange = () => setBell($('bell').value); $('belltry').hidden = !(opt.bell == 'all' || opt.bell == 'reminders');
$('belltry').onclick = async () => { $('belltry').disabled = true; $('bellst').textContent = 'She is thinking of something.'; try { const r = await bellPost({ op: 'try' }); $('bellst').textContent = r.text ? `Sent: "${r.text}"` : r.error == 'enough' ? 'That was enough for today.' : 'She had nothing to say. Talk to her a bit first.'; } catch { $('bellst').textContent = 'That did not work. Check your internet and try again.'; } $('belltry').disabled = false; };
if (opt.bell == 'all' || opt.bell == 'reminders') navigator.serviceWorker?.register('sw.js', { scope: '/other/glovia/' }).catch(() => {});
$('follow').checked = opt.news !== false; $('follow').onchange = () => { opt.news = $('follow').checked; saveOpt(); newsT = 0; readNews(); };
$('sayf').onsubmit = e => { e.preventDefault(); const s = $('sayt').value.trim(); if (!s || state != 'on') return; conv.sendUserMessage(s); say(true, s); $('sayt').value = ''; };

/* ---------- her: rings of dots, each a particle on a spring. Her mood decides how they move ---------- */
// sp turning, br/bs breathing (size, speed), wd width, lb/ln waves around the edge (size, how many), lx/ly leaning, tw twist between rings,
// jt restlessness, bt heartbeat, dz dot size. She changes mood with the tone she speaks in ([curious], [softly] ...), and by herself with the moment.
const MOODS = {
  calm:    { sp: .04, br: .018, bs: 1.5, wd: 1,    lb: .10, ln: 3, lx: 0,   ly: 0,   tw: 0,   jt: .20, bt: 0,   dz: 1 },
  lively:  { sp: .16, br: .035, bs: 3.2, wd: 1.04, lb: .55, ln: 5, lx: 0,   ly: -.3, tw: .15, jt: .30, bt: 0,   dz: 1.12 },
  curious: { sp: .06, br: .020, bs: 2.0, wd: 1.02, lb: .30, ln: 2, lx: .55, ly: -.9, tw: .35, jt: .22, bt: 0,   dz: 1.05 },
  amused:  { sp: .10, br: .030, bs: 4.6, wd: 1.02, lb: .45, ln: 7, lx: 0,   ly: 0,   tw: 0,   jt: .55, bt: 0,   dz: 1.08 },
  caring:  { sp: .02, br: .010, bs: 1.1, wd: .92,  lb: .05, ln: 2, lx: 0,   ly: .2,  tw: 0,   jt: .10, bt: 1,   dz: 1.10 },
  thinking:{ sp: .12, br: .012, bs: 1.2, wd: .95,  lb: .12, ln: 3, lx: 0,   ly: 0,   tw: 1.1, jt: .12, bt: 0,   dz: .85 },
  serious: { sp: .015,br: .008, bs: 1.0, wd: .94,  lb: 0,   ln: 3, lx: 0,   ly: 0,   tw: 0,   jt: .04, bt: 0,   dz: 1 },
  sleepy:  { sp: .015,br: .035, bs: .7,  wd: .97,  lb: .08, ln: 2, lx: 0,   ly: .7,  tw: 0,   jt: .10, bt: 0,   dz: .82 }
};
const TONE = [[/laugh|giggl|chuckl|amus|teas|playful|mischiev/i, 'amused'], [/excit|happy|cheer|energ|proud|surpris|enthus/i, 'lively'], [/curious|intrigu|interest|wonder/i, 'curious'], [/soft|gentl|warm|car(ing|e)|tender|whisper|sympath|reassur/i, 'caring'], [/think|thought|hmm|paus|sigh/i, 'thinking'], [/serious|concern|worr|calm|sad|firm/i, 'serious']];
let mood = 'calm', moodT = 0;
const feel = (m, s = 9) => { if (MOODS[m]) { mood = m; moodT = performance.now() + s * 1000; } };
function hearTone(s) { const tag = /\[([^\]]+)\]/.exec(s)?.[1] || '', t = tag && TONE.find(x => x[0].test(tag)); feel(t ? t[1] : /\?\s*$/.test(s) ? 'curious' : /!/.test(s) ? 'lively' : 'calm', 6 + s.length / 14); }
const restMood = () => { const h = new Date().getHours(); return state == 'wait' || thinking ? 'thinking' : state == 'on' ? 'curious' : h >= 23 || h < 6 ? 'sleepy' : 'calm'; };
let bd = null;   // the dots as lit beads (look/beads.js); flat dots until those are there, or where 3D is missing
import('./look/beads.js').then(m => { const c = $('beads'), q = m.createBeads(c, P.length); q.size(cv.clientWidth || 300, cv.clientHeight || 300); cx.clearRect(0, 0, W, H); bd = q; if (still) paint(0); }).catch(e => console.warn('beads', e));
const cv = $('dots'), cx = cv.getContext('2d'), still = matchMedia('(prefers-reduced-motion:reduce)').matches, N = 12, P = [], G = { ...MOODS.calm };
for (let r = 0; r <= N; r++) for (let k = 0, m = r * 6 || 1; k < m; k++) P.push({ r, u: r / N, a: k / m * Math.PI * 2 + r * .13, x: 0, y: 0, vx: 0, vy: 0, q: 0, s: Math.random() });
let W = 0, H = 0, lvl = 0, touch = null, mix = 0, hue = 0, turn = 0, phase = 0, ring = 9, prev = 0;
const sizer = new ResizeObserver(() => { const d = Math.min(2, devicePixelRatio || 1); W = cv.clientWidth; H = cv.clientHeight; cv.width = W * d; cv.height = H * d; cx.setTransform(d, 0, 0, d, 0, 0); if (W && H) bd?.size(W, H); if (still) paint(0); }); sizer.observe(cv);
const ripple = () => { ring = 0; };   // one wave from the middle outwards: something happened (she answers the call, you arrive somewhere)
for (const n of ['pointerdown', 'pointermove']) cv.addEventListener(n, e => { const r = cv.getBoundingClientRect(); if (n == 'pointerdown' || e.pointerType == 'mouse' || e.buttons) touch = { x: e.clientX - r.left - W / 2, y: e.clientY - r.top - H / 2 }; });
for (const n of ['pointerup', 'pointerleave', 'pointercancel']) cv.addEventListener(n, () => touch = null);
const lerp = (a, z, f) => a + (z - a) * f, CD = [42, 13, 8], CS = [255, 246, 238], CL = [255, 217, 184];
function paint(t) {
  const dt = Math.min(.05, (t - prev) / 1000 || 0), on = state == 'on', talking = on && mode == 'speaking', T = t / 1000; prev = t; let to = 0, bars = null;
  if (t > moodT) mood = restMood(); for (const k in G) if (k != 'ln') G[k] = lerp(G[k], MOODS[mood][k], .035); if (G.ln != MOODS[mood].ln) { G.lb *= .8; if (G.lb < .03) G.ln = MOODS[mood].ln; }
  if (on && conv && !typed) try { to = talking ? conv.getOutputVolume() : muted ? 0 : conv.getInputVolume(); if (talking) bars = conv.getOutputByteFrequencyData(); } catch {}
  if (typed && talking) to = .22 + .12 * Math.sin(T * 7); lvl = lerp(lvl, Math.min(1, to * 2.2), .25); mix = lerp(mix, on ? 1 : 0, .06); hue = lerp(hue, talking ? 1 : 0, .1);
  turn += G.sp * dt; phase += G.bs * dt; ring += dt * 1.5; const R = Math.min(W, H) * .42, st = R / N, bp = (T * .95) % 1, beat = G.bt * (Math.exp(-((bp * 9) ** 2)) + .6 * Math.exp(-(((bp - .27) * 11) ** 2)));
  if (!bd) cx.clearRect(0, 0, W, H); const c = [0, 1, 2].map(i => lerp(CD[i], lerp(CL[i], CS[i], hue), mix) | 0); cx.fillStyle = `rgb(${c})`; cx.beginPath();
  for (const p of P) {
    const u = p.u, a = p.a + (still ? 0 : turn * (p.r % 2 ? 1 : -1) + G.tw * u * .5 * Math.sin(phase * .6)), f = bars?.length ? bars[Math.min(bars.length - 1, u * bars.length * .7 | 0)] / 255 : 0;
    const wave = still ? .5 : .5 + .5 * Math.sin(on && !talking ? T * 2.2 + u * 7 : phase * .9 - u * 5), front = Math.exp(-(((u - ring) * 5) ** 2));   // listening: the waves run inwards, to her
    const d = p.r * st * (G.wd + (still ? 0 : G.br * Math.sin(phase)) + beat * .035) + (still ? 0 : st * (G.jt * Math.sin(T * 1.1 + p.s * 6.3) + (G.lb * 1.3 + lvl * 1.3) * Math.sin(p.a * G.ln + phase * 1.3) * u + f * 1.3 * u + front * 1.1));
    const lean = (1 - u * u) * st, gx = Math.cos(a) * d + G.lx * lean * Math.sin(phase * .45), gy = Math.sin(a) * d + G.ly * lean, q = st * G.dz * (.14 + .10 * wave + beat * .06 + lvl * .15 * (1 - u * .4) + f * .18 + front * .14);
    if (still) { p.x = gx; p.y = gy; p.q = q; } else {
      if (touch) { const dx = p.x - touch.x, dy = p.y - touch.y, l = Math.hypot(dx, dy) || 1, z = R * .38; if (l < z) { const k = (1 - l / z) * 1.5; p.vx += dx / l * k; p.vy += dy / l * k; } }
      p.vx = (p.vx + (gx - p.x) * .05) * .78; p.vy = (p.vy + (gy - p.y) * .05) * .78; p.x += p.vx; p.y += p.vy; p.q = lerp(p.q, q, .22); }
    if (bd) continue; const x = W / 2 + p.x, y = H / 2 + p.y, z = Math.max(.6, Math.min(st * .48, p.q)); cx.moveTo(x + z, y); cx.arc(x, y, z, 0, 6.2832);
  }
  if (bd) bd.draw(P, st, c); else cx.fill();
}
if (!still) (function loop(t) { if (W && document.visibilityState == 'visible' && (!$('talkv').hidden || innerWidth >= 900)) paint(t || 0); requestAnimationFrame(loop); })(0);

/* ---------- places ---------- */
let L = null, map = null, layer = null, meMark = null, pick = null;
const load = (t, a) => new Promise((ok, no) => { const e = document.createElement(t); Object.assign(e, a); e.onload = ok; e.onerror = no; document.head.append(e); });
async function openMap() {
  if (!map) try { if (!window.L) { await Promise.all([load('link', { rel: 'stylesheet', href: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.css' }), load('script', { src: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.js' })]); } L = window.L; if (map) return; $('map').replaceChildren(); map = L.map('map', { zoomControl: false }).setView([52.2, 5.3], 7); L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', { maxZoom: 19, attribution: '© OpenStreetMap contributors' }).addTo(map); layer = L.layerGroup().addTo(map); fit(); } catch { return; }
  map.invalidateSize(); marks();
}
const icon = (s, c) => L.divIcon({ className: '', iconSize: [s, s], html: `<div class="dot ${c}"></div>` });
function fit() { const a = b.top().slice(0, 12).map(x => [x.p.la, x.p.lo]); if (b.fix) a.push([b.fix.la, b.fix.lo]); if (a.length) map.fitBounds(a, { padding: [30, 30], maxZoom: 15 }); }
function me() { if (!map || !b.fix) return; const c = [b.fix.la, b.fix.lo]; if (meMark) meMark.setLatLng(c); else meMark = L.marker(c, { icon: icon(18, 'me'), zIndexOffset: 999, title: 'You' }).addTo(map); }
function marks() { if (!layer) return; layer.clearLayers(); for (const { p, ms } of b.top()) L.marker([p.la, p.lo], { icon: icon(Math.round(18 + Math.min(26, Math.sqrt(ms / 36e5) * 4)), ''), title: b.label(p) }).on('click', () => edit(p)).addTo(layer); me(); }
function edit(p) { pick = p; const s = b.stats(p.id); $('ptitle').textContent = b.label(p); $('pinfo').textContent = `${s.n} visit${s.n == 1 ? '' : 's'}, ${long(s.ms)} in total. ${[p.geo?.street, p.geo?.city].filter(Boolean).join(', ')}`; $('pname').value = p.name; $('pkind').value = p.kind; $('pdlg').showModal(); }
$('pdlg').onclose = () => { const v = $('pdlg').returnValue; if (v == 'save') { pick.name = $('pname').value.trim(); pick.kind = $('pkind').value; pick.at = Date.now(); } else if (v == 'drop') b.drop('places', pick.id); else return; keep(true); draw(); here(); };
function drawPlaces() {
  const t = b.top(), m = Math.max(1, ...t.map(x => x.ms)); $('plist').replaceChildren(...t.map(({ p, n, ms, last }) => { const li = el('li'), q = el('button'), i = el('i'); i.style.width = Math.max(2, ms / m * 100) + '%'; { const im = el('img', 'stamp'); im.src = pics[KINDS.includes(p.kind) ? p.kind : 'other'].src; im.alt = ''; q.append(im); } q.append(el('b', '', b.label(p)), el('span', '', long(ms)), el('span', '', `${p.name ? p.kind + ', ' : ''}${n} visit${n == 1 ? '' : 's'}`), el('span', '', last ? shortDay(last) : ''), i); q.onclick = () => edit(p); li.append(q); return li; }));
  if (!t.length) $('plist').append(el('li', 'soft', opt.loc ? 'No places yet. Stay somewhere for a minute with the app open and it shows up here.' : 'Turn on location in Setup and your places show up here.')); marks();
}

/* ---------- people ---------- */
let who = null, wrote = '';
// everybody gets a sign of their own: a ring of dots, its shape and colour made from the name
const INKS = ['#c43d25', '#b8791f', '#2f7266', '#3b4a8c', '#6d7a2f', '#7d3f6b', '#9c5130', '#40708f'];
function emblem(p, px) { let s = 7; for (const c of norm(p.name)) s = (s * 31 + c.codePointAt(0)) % 2147483646 + 1; const r = () => (s = s * 16807 % 2147483647) / 2147483647, c = el('canvas', 'emblem'), x = c.getContext('2d'); r(); c.width = c.height = px; const ink = INKS[r() * INKS.length | 0], n = 2 + r() * 5 | 0, am = .12 + r() * .3, tw = r() * 2 - 1, ph = r() * 6.28, big = r() < .5, u = px / 13; x.fillStyle = ink; for (let q = 0; q <= 5; q++) for (let i = 0, m = q * 6 || 1; i < m; i++) { const a = i / m * 6.2832 + q * .13 + tw * q * .16, d = q * u * (1 + am * Math.sin(a * n + ph) * q / 5) / (1 + am * .8), z = u * (big ? .42 - q * .045 : .2 + q * .04); x.beginPath(); x.arc(px / 2 + Math.cos(a) * d, px / 2 + Math.sin(a) * d, z, 0, 7); x.fill(); } c.setAttribute('aria-hidden', 'true'); return c; }
const shortDay = t => { const n = Date.now(), k = dayId(t); return k == dayId(n) ? 'today' : k == dayId(n - 864e5) ? 'yesterday' : new Date(t).toLocaleDateString('en-GB', { day: 'numeric', month: 'short' }); };
const daysAgo = k => dayName(b.bounds(k)[0], Date.now());
function editPerson(p) { who = p; $('wtitle').textContent = p ? p.name : 'Somebody new'; $('winfo').textContent = p?.days.length ? `Came up on ${p.days.length} day${p.days.length == 1 ? '' : 's'}, last ${daysAgo(p.days.at(-1))}.` : ''; $('wname').value = p?.name || ''; $('wrel').value = p?.rel || ''; $('wbond').value = p?.bond || ''; $('wnotes').value = p?.notes.join('\n') || ''; $('wdrop').hidden = !p; $('wdlg').returnValue = ''; $('wdlg').showModal(); }
$('wdlg').onclose = () => {
  const v = $('wdlg').returnValue, name = $('wname').value.trim(), l = $('wnotes').value.split('\n').map(x => x.trim()).filter(Boolean).slice(0, 30);
  if (v == 'drop' && who) b.drop('people', who.id); else if (v == 'save' && name) { if (!who) { const d = b.findPerson(name); b.person(name, $('wrel').value, ''); who = b.findPerson(name); if (d) l.unshift(...who.notes); else who.days = []; } else who.name = name; who.rel = $('wrel').value.trim(); const w = $('wbond').value.trim(); if (w != (who.bond || '')) { who.bond = w; if (w) who.own = 1; else delete who.own; } who.notes = [...new Set(l)]; who.at = Date.now() + 1; } else return; keep(true); draw();
};
$('wadd').onclick = () => editPerson(null);
// the profile: who it is, how the two are together, what she knows, when and where they came up
function profile(p) {
  who = p; const s = b.story(p), sec = (t, i, ...c) => { const h = el('h3'); h.append(ico(i), document.createTextNode(t)); return [h, ...c]; }, list = l => { const u = el('ul', 'plain'); u.append(...l.map(x => el('li', '', x))); return u; };
  $('vdots').replaceChildren(emblem(p, 176)); $('vname').textContent = p.name; $('vrel').textContent = p.rel ? p.rel[0].toUpperCase() + p.rel.slice(1) : 'Not known yet who this is to you';
  const days = el('ul', 'vdays'); days.append(...s.days.slice(0, 40).map(d => { const li = el('li'), q = el('button'), n = daysAgo(d.k); q.type = 'button'; q.append(el('b', '', n[0].toUpperCase() + n.slice(1)), el('span', '', d.x || 'Came up while you talked.')); q.onclick = () => { $('vdlg').close(); goDay(d.k); show('lifev'); }; li.append(q); return li; }));
  $('vbody').replaceChildren(...sec('You and ' + p.name, 'heart', el('p', p.bond ? '' : 'soft', p.bond || 'Glovia writes this when she has heard more.')), ...sec('What Glovia knows', 'spark', p.notes.length ? list(p.notes) : el('p', 'soft', 'Nothing yet.')),
    ...(s.places.length ? sec('Places', 'pin', list(s.places.map(x => b.label(x)))) : []), ...(s.days.length ? sec('Days', 'book', days) : [])); $('vdlg').showModal(); $('vdlg').scrollTop = 0;
}
$('vedit').onclick = () => { $('vdlg').close(); editPerson(who); }; $('vclose').onclick = () => $('vdlg').close();
function drawPeople() {
  const l = b.folk(); $('wlist').replaceChildren(...l.map(p => { const li = el('li'), q = el('button'); q.append(emblem(p, 88), el('b', '', p.name), el('span', '', p.days.length ? shortDay(b.bounds(p.days.at(-1))[0] + 432e5) : ''), el('span', 'w', [p.rel, p.notes.at(-1)].filter(Boolean).join('. '))); q.onclick = () => profile(p); li.append(q); return li; }));
  $('youbox').hidden = false; $('mindbox').hidden = !b.S.mind.list?.length; $('mind').replaceChildren(...(b.S.mind.list || []).map(x => el('li', '', x)));
  const F = live(b.S.facts), box = []; for (const a in AREAS) { const l = F.filter(f => f.area == a); if (!l.length) continue; const u = el('ul', 'facts'); u.append(...l.slice().reverse().map(f => { const li = el('li'), x = el('button', 'x'); x.setAttribute('aria-label', 'Delete ' + f.x); x.onclick = () => { b.drop('facts', f.id); keep(true); draw(); }; x.append(ico('trash')); li.append(el('span', '', f.x), x); return li; })); const h = el('p', 'soft', AREAS[a]); h.style.marginTop = '14px'; box.push(h, u); }
  $('facts').replaceChildren(...(box.length ? box : [el('p', 'soft', 'Nothing yet. She learns it while you talk.')]));
  if (!l.length) $('wlist').append(el('li', 'soft', 'Nobody yet. Tell Glovia about the people in your life and they show up here.'));
}

/* ---------- journal: a book. look/book.js draws it, the words are ordinary text laid on its page ---------- */
const pics = Object.fromEntries(KINDS.map(k => { const i = new Image(); i.src = `look/stamps/${k}.png`; return [k, i]; })), GAP = 60, cap = s => s[0].toUpperCase() + s.slice(1);
let day = dayId(Date.now()), pg = 0, pages = 1, bk = null, bkWait = null, sky = '', hold = null, film = null;
const written = () => [...new Set([...live(b.S.days).map(x => x.id), ...live(b.S.moments).map(m => dayId(m.t)), ...live(b.S.visits).filter(v => b.place(v.p)).map(v => dayId(v.a)), dayId(Date.now())])].filter(k => k <= dayId(Date.now())).sort();
const LIST = 'days', book_ = () => [LIST, ...written()];   // the first page of the book: all days
const goDay = k => { day = k; pg = 0; drawLife(); };
function sheetOf(k) {
  if (k == LIST) {
    const u = el('ul', 'index'); u.append(...written().reverse().map(d => { const li = el('li'), q = el('button'), t = (live(b.S.days).find(y => y.id == d)?.x || b.dayText(d).split('\n').join(', ') || 'An empty page').replace(/\s+/g, ' '), n = Math.floor(($('leaf').clientWidth - 40) / 9.4), D = new Date(b.bounds(d)[0]); q.append(el('b', '', d == dayId(Date.now()) ? 'Today' : D.toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long' })), el('span', '', t.length > n ? t.slice(0, n).replace(/\s\S*$/, '') + '...' : t)); q.onclick = () => flip(1, [d, 0]); li.append(q); return li; }));
    const p = el('p', 'ink with'), dl = el('button', '', 'Download the journal'); dl.onclick = saveBook; p.append(dl); return [el('h3', 'dname', 'All days'), u, p];
  }
  const [s, e] = b.bounds(k), y = live(b.S.days).find(x => x.id == k), R = b.timeline(s, e), P = live(b.S.people).filter(p => p.days.includes(k)), D = new Date(s), today = k == dayId(Date.now()), out = [], w = $('leaf').clientWidth - 40, n = Math.max(1, Math.floor((w + 12) / 118));
  out.push(el('h3', 'dname', D.toLocaleDateString('en-GB', { weekday: 'long' })), el('p', 'ddate', D.toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' }) + (today ? ', today' : '')));
  const V = [...new Map(R.filter(r => r.v).map(r => [r.p.id, r])).values()].slice(0, n);
  if (V.length) { const box = el('div', 'stamps'); V.forEach((r, i) => { const f = el('figure'), im = el('img'); im.src = pics[KINDS.includes(r.p.kind) ? r.p.kind : 'other'].src; im.dataset.k = KINDS.includes(r.p.kind) ? r.p.kind : 'other'; im.alt = ''; im.width = 96; im.height = 72; f.dataset.r = [-3, 2, -1.5][i % 3]; im.style.transform = `rotate(${f.dataset.r}deg)`; f.append(im, el('figcaption', '', b.label(r.p))); box.append(f); }); out.push(box); }
  if (y) for (const x of y.x.split(/\n+/)) out.push(el('p', 'ink', x)); else out.push(el('p', 'ink faint', today ? R.length ? 'She writes this page after you talk.' : 'An empty page. Tell Glovia about your day and she writes it here.' : 'Not written yet.'));
  if (P.length) { const p = el('p', 'ink with', 'With '); P.forEach((q, i) => { const u = el('button', '', q.name); u.onclick = () => profile(q); p.append(...(i ? [i == P.length - 1 ? ' and ' : ', '] : []), u); }); out.push(p); }
  if (R.length) { const u = el('ul', 'log'); u.append(...R.map(r => { const li = el('li'), q = el('button'), t = r.v ? `${b.label(r.p)}, ${r.v.s - r.v.a < MIN ? 'seen there' : long(r.v.s - r.v.a)}` : r.m.x; q.append(el('time', '', hm(Math.max(r.t, s))), el('span', '', t)); q.onclick = async () => { if (await ask('Take this out?', t, 'Take it out')) { b.drop(r.v ? 'visits' : 'moments', (r.v || r.m).id); keep(true); draw(); } }; li.append(q); return li; })); out.push(u); }
  return out;
}
function setPage(n) { const w = $('flow').clientWidth; pages = Math.max(1, Math.round(($('flow').scrollWidth + GAP) / (w + GAP))); pg = Math.max(0, Math.min(pages - 1, n)); $('flow').style.transform = `translateX(${-pg * (w + GAP)}px)`; }
function drawLife() {
  if (hold) return; const D = book_(); if (!D.includes(day)) day = D.findLast(k => k <= day) || D.at(-1); $('flow').replaceChildren(...sheetOf(day)); setPage(pg); buttons(); if (!bkWait) book(); else if (bk) { lay(); const l = [daylight(), !!b.wx && !/sun|moon/.test(wxIcon(b.wx))].join(); if (l != sky) bk.light(...(sky = l).split(',').map(x => x == 'true')); }
}
function buttons() { $('jedit').disabled = $('jplay').disabled = day == LIST; $('jall').setAttribute('aria-pressed', day == LIST); const D = book_(), i = D.indexOf(day); $('dprev').disabled = !pg && i <= 0; $('dnext').disabled = pg == pages - 1 && i == D.length - 1; }
const beyond = d => { if (d > 0 ? pg < pages - 1 : pg > 0) return [day, pg + d]; const D = book_(), k = D[D.indexOf(day) + d]; return k && [k, 0]; };
// the hand on the page: old and new page become pictures, the sheet between them turns
function grab(d, to = beyond(d)) {
  if (!to || hold) return null; const from = [day, pg], go = ([k, n]) => { if (k != day) { day = k; $('flow').replaceChildren(...sheetOf(k)); } setPage(n); };
  if (!bk || still) { go(to); buttons(); return null; }
  const was = bk.snap($('leafin'), pics); go(to); const next = bk.snap($('leafin'), pics); $('leaf').classList.add('turning'); const h = bk.turn(d, was, next);
  return hold = { set: h.set, async drop(done) { await h.go(done); if (!done) go(from); $('leaf').classList.remove('turning'); h.end(); hold = null; buttons(); } };
}
const flip = (d, to) => grab(d, to)?.drop(true);
$('dprev').onclick = () => flip(-1); $('dnext').onclick = () => flip(1);
{ let a = null; const L = $('leaf');   // swipe: the page follows the finger
  L.addEventListener('pointerdown', e => { if (e.isPrimary && !hold) a = { x: e.clientX, y: e.clientY, t: e.timeStamp, h: null, d: 0 }; });
  addEventListener('pointermove', e => { if (!a || !e.isPrimary) return; const dx = e.clientX - a.x; if (!a.d) { if (Math.abs(dx) < 12) return; if (Math.abs(e.clientY - a.y) > Math.abs(dx)) { a = null; return; } a.d = dx < 0 ? 1 : -1; a.h = grab(a.d); if (!a.h) { a = null; return; } } a.p = Math.max(0, Math.min(1, -dx * a.d / L.clientWidth)); a.h.set(a.p); });
  for (const n of ['pointerup', 'pointercancel']) addEventListener(n, e => { const q = a; a = null; if (q?.h) { L.addEventListener('click', c => { c.stopPropagation(); c.preventDefault(); }, { capture: true, once: true }); setTimeout(() => L.dispatchEvent(new Event('click')), 0); q.h.drop(n == 'pointerup' && (q.p > .3 || (e.timeStamp - q.t < 350 && q.p > .06))); } });
  $('lifev').addEventListener('keydown', e => { if (e.key == 'ArrowRight') flip(1); else if (e.key == 'ArrowLeft') flip(-1); });
}
const daylight = () => { const h = new Date().getHours(); return b.wx ? !!b.wx.day : h >= 7 && h < 19; };
function lay() { if (!bk || $('lifev').hidden) return; const v = $('lifev').getBoundingClientRect(), r = $('leaf').getBoundingClientRect(), k = [v.width, v.height, r.left - v.left, r.top - v.top, r.width, r.height].join(); if (k == lay.k) return; lay.k = k; bk.layout(v.width, v.height, { x: r.left - v.left, y: r.top - v.top, w: r.width, h: r.height, top: 18 }); }
function book() {
  bkWait = (async () => {
    try { await Promise.all([document.fonts.load('500 26px Caveat'), document.fonts.load('700 46px Caveat')]).catch(() => {}); const m = await import('./look/book.js'); bk = m.createBook($('bookc')); lay(); const l = [daylight(), !!b.wx && !/sun|moon/.test(wxIcon(b.wx))]; sky = l.join(); bk.light(...l); $('lifev').classList.add('gl'); setPage(pg); buttons(); if (!still && !$('lifev').hidden && !hold) { $('leaf').classList.add('turning'); await bk.open(); $('leaf').classList.remove('turning'); } }
    catch (e) { console.warn('book', e); bk = null; } })();
  new ResizeObserver(() => { if ($('lifev').hidden) return; lay(); setPage(pg); buttons(); }).observe($('lifev'));
}
$('jedit').onclick = () => { wrote = day; $('jtext').value = live(b.S.days).find(x => x.id == wrote)?.x || ''; $('jdlg').returnValue = ''; $('jdlg').showModal(); };
$('jdlg').onclose = () => { if ($('jdlg').returnValue != 'save') return; const x = $('jtext').value.trim(); if (x == (live(b.S.days).find(y => y.id == wrote)?.x || '')) return; b.write(wrote, x, true); keep(true); draw(); };
$('jall').onclick = () => day == LIST ? flip(1, [written().at(-1), 0]) : flip(-1, [LIST, 0]);
function saveBook() { const D = live(b.S.days).map(y => { const P = live(b.S.people).filter(p => p.days.includes(y.id)).map(p => p.name), ev = b.dayText(y.id); return `${new Date(b.bounds(y.id)[0]).toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long', year: 'numeric' })}\n\n${y.x}${P.length ? '\n\nPeople: ' + P.join(', ') : ''}${ev ? '\n\n' + ev : ''}`; }); const u = URL.createObjectURL(new Blob([D.join('\n\n\n')], { type: 'text/plain' })), a = el('a'); a.href = u; a.download = `journal-${dayId(Date.now())}.txt`; a.click(); setTimeout(() => URL.revokeObjectURL(u), 9000); }
// play this day: look/film.js makes a short film of what the page knows
// and she tells it (or the old sailor does), live: the agent opens, gets the page as a message from the app, and tells it in their own way. The film
// follows the voice. After it they are simply there, listening. Without a microphone, or when typing is on, the same story plays as text.
const wait = ms => new Promise(r => setTimeout(r, ms)), bare = x => EL.stripAudioTags(x).replace(/\s+/g, ' ').trim(), letters = x => norm(x).replace(/ /g, '');
const cut = x => (bare(x).match(/[^.!?]+[.!?]+["')]*|[^.!?]+$/g) || []).map(q => q.trim()).filter(Boolean).reduce((a, q) => { const l = a.at(-1); if (l && (l.length < 28 || q.length < 14) && l.length + q.length < 130) a[a.length - 1] = l + ' ' + q; else a.push(q); return a; }, []).slice(0, 12);
function teller(k, heard) {
  const wd = new Date(b.bounds(k)[0]).toLocaleDateString('en-GB', { weekday: 'long' }), n = b.S.name.x, people = live(b.S.people).filter(p => p.days.includes(k)).map(p => `${p.name}${p.rel ? ` (${p.rel})` : ''}`).join(', '), day_ = k == dayId(Date.now()) ? 'today' : `${daysAgo(k)}`;
  const say_ = `tell them the story of ${day_} now, out loud, as a friend who gives the day back to them. This one time you may talk longer: six to eight short sentences in a row, in the order it happened, fully in your own character${sailor() ? ', with two or three real jokes with a punchline and your parrot in it' : ', with your dry humour'}. Say everything that happened, name the places and the people, and close the day kindly. Do not ask a question, use no tools, and invent nothing about their day. If something in it is sad or serious, tell that part softly and without a joke. The journal page: "${(live(b.S.days).find(x => x.id == k)?.x || 'empty').replace(/"/g, "'").slice(0, 3000)}" What was logged: ${b.dayText(k).replace(/\n/g, '; ').slice(0, 1500) || 'nothing'}. People: ${people || 'nobody'}.`;
  let c = null, phase = 0, g = null, quiet = 0, early = [], t0 = 0; const go = () => { if (phase || !c) return; phase = 1; c.sendUserMessage(`(app: ${say_})`); };
  return {
    first: sailor() ? `[laughs] Arrr, sit down${n ? ', ' + n : ''}, and let old Barnaby tell ye about ${day_ == 'today' ? 'today' : 'yer ' + wd}!` : `[playful] Right${n ? ', ' + n : ''}. Get comfortable. This was ${day_ == 'today' ? 'today' : 'your ' + wd}.`,
    ready(x, asText) { c = x; if (asText) go(); },
    text(x) { if (!phase || g) return; const l = cut(x); if (!l.length) return; g = follower(l); early.forEach(a => g.letters(a)); if (t0) g.voice(t0); heard(l, g); },
    letters(a) { if (phase) g ? g.letters(a) : early.push(a); },
    mode(m) { clearTimeout(quiet); if (m == 'speaking') { if (phase) { t0 ||= performance.now(); g?.voice(t0); } } else quiet = setTimeout(() => { if (!phase) go(); else if (g?.on) g.finish(); }, phase ? 1100 : 350); }
  };
}
// where the voice is: which line, and how far in it. Exact when the voice sends the time of each letter, else reckoned from its usual speed
function follower(lines) {
  const L = lines.map(x => letters(bare(x))), N = L.map((_, i) => L.slice(0, i).join('').length), all = L.join('').length, at = []; let t0 = 0, len = 0, tag = false, done = 0;
  return {
    letters(a) { const c = a.chars || [], s = a.char_start_times_ms || a.charStartTimesMs || [], d = a.char_durations_ms || a.charDurationsMs || a.charsDurationsMs || []; c.forEach((x, i) => { if (x == '[') tag = true; if (!tag && letters(x)) at.push(len + (s[i] || 0)); if (x == ']') tag = false; }); if (c.length) len += (s[c.length - 1] || 0) + (d[c.length - 1] || 0); },
    voice(t) { t0 ||= t || performance.now(); }, finish() { done ||= performance.now(); }, get on() { return !!t0; }, get over() { return !!done; },
    now() { if (!t0) return [0, 0]; let n; const t = performance.now() - t0; if (at.length > 8) { n = at.findIndex(x => x > t); if (n < 0) n = at.length; } else n = t / 1000 * 12.5; if (done) n = all; n = Math.min(n, all); let i = N.findLastIndex(x => x <= n); return [i, Math.min(1, (n - N[i]) / Math.max(1, L[i].length))]; }
  };
}
$('jplay').onclick = async () => {
  if (film) return; const k = day, [s, e] = b.bounds(k), y = live(b.S.days).find(x => x.id == k), R = b.timeline(s, e), stops = R.filter(r => r.v).map(r => ({ name: b.label(r.p), time: hm(Math.max(r.t, s)), kind: r.p.kind, la: r.p.la, lo: r.p.lo })).filter((x, i, l) => !i || x.name != l[i - 1].name).slice(0, 8);
  const plain = (y ? y.x.match(/[^.!?\n]+[.!?]*/g) || [] : R.filter(r => r.m).map(r => r.m.x)).map(x => x.trim()).filter(Boolean).slice(0, 10); if (!plain.length && !stops.length) return note('There is nothing on this page yet.');
  const D = new Date(s), P = live(b.S.people).filter(p => p.days.includes(k)).map(p => ({ name: p.name, rel: p.rel, dots: emblem(p, 168) })), wd = D.toLocaleDateString('en-GB', { weekday: 'long' }), me = film = { stop: false, told: false }; $('film').hidden = false; $('filmx').focus();
  try {
    const m = await import('./look/film.js'), make = lines => m.film($('filmc'), { title: wd, date: D.toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' }), stops: lines == plain || !stops.length ? stops : lines.map((x, i) => stops.find(q => norm(q.name).length > 3 && norm(x).includes(norm(q.name))) || stops[Math.round(i * (stops.length - 1) / Math.max(1, lines.length - 1))]), lines, people: P, end: `That was ${wd}.` }, pics); if (me.stop) return;
    let f = make(plain), v = null, t = 0, prev = 0, w = 0, ready = false; const who = sailor() ? 'Barnaby' : 'Glovia';
    (async () => {
      const c = conv; if (state != 'off') stop('One second.'); await Promise.resolve(c?.endSession()).catch(() => {}); if (c) await wait(700); if (me.stop) return;
      const T = text => teller(k, (l, g) => { if (me.stop) return; f = make(l); if (!text) { v = g; me.told = true; } ready = true; });
      if (!(!opt.quiet && await start(false, true, T(false)))) { if (me.stop) return; me.text = true; if (!await start(true, true, T(true))) ready = true; }
      await wait(25000); if (!ready) { ready = true; if (!me.stop) stop('Tap the dots to talk.'); }
    })().catch(x => { console.warn('story', x); ready = true; });
    (function step(now) {
      if (me.stop) return; const dt = Math.min(.1, (now - prev) / 1000 || 0), S = f.shots, last = S.at(-1); prev = now;
      if (!ready || (v && !v.on && w < 40)) { w += dt; t = Math.min(1.5, t + dt); }                       // the title, until the voice begins
      else if (v?.on && (!v.over || t < last.z)) { const [i, u] = v.now(), q = S[Math.min(S.length - 1, i)], to = v.over ? last.z + .01 : q.a + u * (q.z - q.a); t += Math.max(0, Math.min(to - t, dt * (t < q.a ? 5 : 2.5))); if (state != 'on') { v.finish(); t += dt; } }
      else t += dt;
      f.draw(Math.min(f.total, t), w, ready ? '' : `${who} is getting ready`); if (t < f.total + .6) requestAnimationFrame(step); else shut(true);
    })(performance.now());
  } catch (x) { console.warn('film', x); shut(); note('The film could not start. Check your internet.'); }
};
// the film is over: she stays and listens. Closed halfway: she stops too
function shut(end) { const f = film; if (!f) return; f.stop = true; film = null; $('film').hidden = true; if (end === true) { if (f.told && state == 'on' && !left) conv.setMicMuted(muted = false); else if (f.text && state != 'off') stop('Tap the dots to talk.'); } else if (f.told || f.text || state != 'off') stop('Tap the dots to talk.'); }
$('filmx').onclick = () => shut(); addEventListener('keydown', e => { if (e.key == 'Escape' && film) shut(); });

/* ---------- setup ---------- */
function drawSetup() { const u = get('use', {}), k = dayId(Date.now()).slice(0, 7); if (document.activeElement != $('myname')) $('myname').value = b.S.name.x; $('voice').value = opt.voice; $('useloc').checked = opt.loc; $('used').textContent = `Talked ${Math.round(u.k == k ? u.m : 0)} min on this device this month. ElevenLabs Starter includes 75. Typing costs very little.`; $('code').textContent = code.match(/.{4}/g).join(' '); $('sync').textContent = saved; $('eyest').textContent = !oco.key ? 'Not connected.' : !eyes.t ? 'Connected.' : eyes.on ? `The camera is on${eyes.bat > 0 ? `, battery ${eyes.bat}%` : ''}.` : 'Connected, but the camera is off now.'; $('eyef').hidden = !!oco.key; $('eyeno').hidden = $('eyetry').hidden = $('eartry').hidden = !oco.key; }
const ask = (q, t, yes, field) => new Promise(ok => { $('aq').textContent = q; $('at').textContent = t; $('ayes').textContent = yes; $('ayes').className = 'btn' + (field ? '' : ' danger'); $('afield').hidden = !field; $('ain').value = ''; $('ask').returnValue = ''; $('ask').onclose = () => ok($('ask').returnValue == 'yes' ? (field ? $('ain').value : true) : null); $('ask').showModal(); });
const whoName = () => { document.querySelector('.top h1').textContent = sailor() ? 'Barnaby' : 'Glovia'; $('sayt').setAttribute('aria-label', $('sayt').placeholder = `Type to ${sailor() ? 'Barnaby' : 'Glovia'}`); };
$('voice').append(...VOICES.map(([v, n]) => { const o = el('option', '', n); o.value = v; return o; })); $('pkind').append(...KINDS.map(k => { const o = el('option', '', k[0].toUpperCase() + k.slice(1)); o.value = k; return o; })); if (!VOICES.some(v => v[0] == opt.voice)) opt.voice = VOICES[0][0]; whoName();
const saveOpt = () => put('opt', opt);
$('voice').onchange = () => { opt.voice = $('voice').value; saveOpt(); whoName(); if (opt.bell && opt.bell != 'off') bellPost({ op: 'set', who: who_(), tz: zone() }).catch(() => {}); if (state != 'off') { stop('One second.'); begin(false); } }; $('useloc').onchange = () => { opt.loc = $('useloc').checked; saveOpt(); locate(opt.loc); if (!opt.loc) { b.fix = null; here(); } };
$('myname').onchange = () => { b.S.name = { x: $('myname').value.trim().slice(0, 40), at: Date.now() }; keep(true); };
$('eyef').onsubmit = async e => { e.preventDefault(); const v = $('eyec').value.replace(/\D/g, ''); $('eyec').value = ''; if (v.length < 4) return; $('eyest').textContent = 'Connecting.'; const r = await eye(false, v); drawSetup(); if (!oco.key) $('eyest').textContent = r.e == 'login' ? 'That code is not right.' : eyeWords[r.e] || 'It did not work. Try again.'; };
$('eyeno').onclick = () => { oco.key = ''; eyes = { on: false, t: 0 }; drawSetup(); };
$('eyetry').onclick = async () => { $('eyetry').disabled = true; $('eyest').textContent = 'Looking.'; const r = await eye(true); $('eyetry').disabled = false; $('eyest').textContent = r.text ? 'She sees: ' + r.text : eyeWords[r.e]; };
$('eartry').onclick = async () => { $('eartry').disabled = true; $('eyest').textContent = 'Listening for 8 seconds.'; const r = await ear(); $('eartry').disabled = false; $('eyest').textContent = !r.loud ? eyeWords[r.e] : r.text ? 'She hears: "' + r.text + '"' : r.e ? 'Sound comes in (' + r.loud + '), but it could not be written down now.' : 'No clear words (' + r.loud + ').'; };
$('purl').textContent = 'https://error.blue/api/glo/ping';
$('copy').onclick = async () => { try { await navigator.clipboard.writeText(code); face($('copy'), 'copy', 'Copied'); } catch { getSelection().selectAllChildren($('code')); face($('copy'), 'copy', 'Selected, now copy it'); } setTimeout(() => face($('copy'), 'copy', 'Copy code'), 2500); };
// the link that lets Claude be her (src/glo_claude.js). It is shown once: the site keeps only its hash
let linked = null; const linkSay = at => { linked = at; $('linkoff').hidden = !at; face($('linkmake'), 'key', at ? 'Make a new link' : 'Make a private link'); $('linkst').textContent = at ? `Connected since ${dayName(at, Date.now())}.` : ''; };
const linkLook = () => { if (linked == null) { linked = 0; api('link').then(r => r.json()).then(j => linkSay(j.at || 0)).catch(() => { linked = null; }); } };
$('linkmake').onclick = async () => {
  if (linked && !(await ask('Make a new link?', 'The old link stops working, so you have to put the new one in Claude.', 'Make a new link'))) return; $('linkmake').disabled = true; $('linkst').textContent = 'One second.';
  try { dirty = true; await push(); const r = await api('link', { method: 'POST', body: JSON.stringify({ tz: Intl.DateTimeFormat().resolvedOptions().timeZone }) }), j = await r.json(); if (!r.ok) throw 0; linkSay(j.at); $('linkst').textContent = 'Your link is ready.'; $('linkurl').textContent = j.url; $('linkbox').hidden = false; } catch { $('linkst').textContent = 'No link was made. Check your internet and try again.'; } $('linkmake').disabled = false;
};
$('linkcopy').onclick = async () => { try { await navigator.clipboard.writeText($('linkurl').textContent); face($('linkcopy'), 'copy', 'Copied'); } catch { getSelection().selectAllChildren($('linkurl')); face($('linkcopy'), 'copy', 'Selected, now copy it'); } setTimeout(() => face($('linkcopy'), 'copy', 'Copy the link'), 2500); };
$('linkoff').onclick = async () => { if (!(await ask('Remove the link?', 'Claude can then no longer read or write what Glovia knows.', 'Remove the link'))) return; try { if (!(await api('link', { method: 'DELETE' })).ok) throw 0; $('linkbox').hidden = true; linkSay(0); $('linkst').textContent = 'The link is off.'; } catch { $('linkst').textContent = 'Not removed: no connection. Try again.'; } };
$('usecode').onclick = async () => {
  const v = await ask('Use another code', 'This device then shows what Glovia knows under that code. What is on this device now stays on error.blue under the old code, so keep that one if you need it.', 'Use it', true); if (v == null) return; const c = v.toUpperCase().replace(/[^A-Z0-9]/g, '');
  if (!/^[A-HJ-NP-Z2-9]{24}$/.test(c)) return note("That code doesn't look right. It has 24 letters and digits."); if (c == code) return;
  if (dirty) { await push(); if (dirty) return note('First connect to the internet, so nothing on this device gets lost.'); }
  try { const r = await fetch('/api/glo/data', { headers: { 'x-glo-code': c } }), j = await r.json(); if (!r.ok || !j.data) return note('Nothing is saved under that code.'); clearTimeout(pushT); wipe(); code = c; put('code', c); await pull(); } catch { note('No connection. Try again.'); }
};
$('export').onclick = () => { const u = URL.createObjectURL(new Blob([JSON.stringify(b.S, null, 1)], { type: 'application/json' })), a = el('a'); a.href = u; a.download = `glovia-${dayId(Date.now())}.json`; a.click(); setTimeout(() => URL.revokeObjectURL(u), 9000); };
$('erase').onclick = async () => { if (!(await ask('Erase everything?', 'All places, days and facts go away, on this device and on error.blue. This cannot be undone.', 'Erase everything'))) return; clearTimeout(pushT); try { while (busy) await new Promise(r => setTimeout(r, 200)); const r = await api('data', { method: 'DELETE' }); if (!r.ok) throw 0; const f = b.fix; wipe(); b.fix = f; note('Erased everywhere.'); $('said').textContent = 'Everything is erased. We start fresh.'; } catch { note('Not erased: no connection with error.blue. Try again.'); } };

/* ---------- all together ---------- */
function drawReminders() { const U = b.upcoming(); $('rems').replaceChildren(...U.map(({ r, t }) => { const li = el('li'), x = el('button', 'x'); x.append(ico('trash')); x.setAttribute('aria-label', 'Delete ' + r.x); x.onclick = () => { b.drop('reminders', r.id); keep(true); draw(); }; li.append(el('span', '', `${cap(dayName(t, Date.now()))} ${hm(t)}${r.rep ? `, ${r.rep}` : ''}: ${r.x}`), x); return li; })); if (!U.length) $('rems').append(el('li', 'soft', 'No reminders. Say: remind me at six to call my mother.')); }
function draw() { if (!$('placesv').hidden) drawPlaces(); if (!$('lifev').hidden) drawLife(); if (!$('peoplev').hidden) drawPeople(); if (!$('setupv').hidden) { drawSetup(); linkLook(); drawReminders(); } }
function show(v) { for (const x of document.querySelectorAll('.view')) x.hidden = x.id != v; for (const q of document.querySelectorAll('nav button')) q.dataset.v == v ? q.setAttribute('aria-current', 'page') : q.removeAttribute('aria-current'); draw(); if (v == 'placesv') openMap(); }
for (const q of document.querySelectorAll('nav button')) q.onclick = () => show(q.dataset.v);
const wide = matchMedia('(min-width:900px)'); wide.onchange = () => { if (wide.matches && !$('talkv').hidden) show('lifev'); }; if (wide.matches) show('lifev');
$('go').onclick = () => { opt.loc = opt.met = true; saveOpt(); $('intro').close(); locate(true); begin(false); }; $('gono').onclick = () => { opt.met = true; saveOpt(); $('intro').close(); here(); begin(false); };
$('intro').oncancel = e => e.preventDefault(); if (!opt.met) $('intro').showModal(); else { locate(opt.loc); begin(true); }
document.addEventListener('visibilitychange', () => { if (document.visibilityState == 'visible') { if (opt.loc) { b.cand = null; locate(true); } if (state != 'on') pull(); returned(); } else { away(); if (dirty) { clearTimeout(pushT); push(); } } });
navigator.storage?.persist?.().catch(() => {}); here(); setInterval(here, MIN); pull().then(think);
window.__glo = { feel, get mood() { return mood; }, get b() { return b; }, onPos, tools, get state() { return state; }, get code() { return code; }, get book() { return bk; }, grab };
}
