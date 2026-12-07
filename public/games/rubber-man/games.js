'use strict';
/* =====================================================================
   GAMES: catching Felix's pages, the two chases, the card catalogue,
   and the finale where you say the names. Plus the chase/epilogue
   scene logic.
   ===================================================================== */

LOGIC.corridor = {
  w: 3400, bounds: [60, 3330], ground: 470, music: 'chase', rain: 0.2, indoor: 1,
  hides: [{ x: 520, type: 'curtain' }, { x: 900, type: 'wardrobe' }, { x: 1280, type: 'curtain' }, { x: 1660, type: 'wardrobe' }, { x: 2040, type: 'curtain' }, { x: 2420, type: 'wardrobe' }, { x: 2800, type: 'curtain' }, { x: 3120, type: 'wardrobe' }],
  exitX: 3290, exitLabel: 'FIRE ESCAPE',
};
LOGIC.stacks = {
  w: 3400, bounds: [60, 3330], ground: 470, music: 'chase', rain: 0, indoor: 1,
  hides: [{ x: 500, type: 'nook' }, { x: 880, type: 'desk' }, { x: 1260, type: 'nook' }, { x: 1640, type: 'desk' }, { x: 2020, type: 'nook' }, { x: 2400, type: 'desk' }, { x: 2780, type: 'nook' }, { x: 3120, type: 'desk' }],
  exitX: 3290, exitLabel: 'SIDE DOOR',
};
LOGIC.epilogue = {
  w: 1600, bounds: [80, 1520], ground: 480, music: 'hope', rain: 0.1,
  actors: [{ id: 'rosa', x: 905, face: -1, when: () => F.burned && !F.signed }],
  hot: [], ghosts: [],
};

/* ---------------- catching the pages ---------------- */
function G_catchPages() {
  return new Promise(res => {
    mode = 'catch';
    GAME.cp = { pages: [], got: 0, need: 6, spawnT: 0.4, t: 0, res, msgT: 0, msg: '' };
    jack.x = clamp(jack.x, 1000, 1700);
  });
}
function cpUpdate(dt) {
  const g = GAME.cp, ground = scene.ground;
  g.t += dt; g.spawnT -= dt; if (g.msgT > 0) g.msgT -= dt;
  jack.x = clamp(jack.x, 880, 1800);
  if (g.spawnT <= 0) {
    g.spawnT = 0.75 + Math.random() * 0.4;
    const r = Math.random(), kind = r < 0.5 ? 'hand' : r < 0.78 ? 'blank' : 'ember';
    g.pages.push({ x: 1340 + (Math.random() - 0.5) * 60, y: 300, vx: (Math.random() < 0.5 ? -1 : 1) * (60 + Math.random() * 190), vy: -(330 + Math.random() * 130), rot: Math.random() * 6, vr: (Math.random() - 0.5) * 4, kind, st: 'up', ph: Math.random() * 6, life: 0 });
  }
  for (const p of g.pages) {
    p.life += dt; p.rot += p.vr * dt;
    if (p.st === 'up') { p.vy += 430 * dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.vy > 0) { p.st = 'fall'; p.vy = p.kind === 'ember' ? 125 + Math.random() * 40 : 52 + Math.random() * 22; } }
    else if (p.st === 'fall') {
      p.x += (Math.sin(g.t * 2.6 + p.ph) * 50 + p.vx * 0.4) * dt; p.vx *= 0.995; p.y += p.vy * dt;
      if (Math.abs(p.x - jack.x) < 44 && p.y > ground - 235 && p.y < ground - 90 && jack.stun <= 0) {
        p.st = 'gone';
        if (p.kind === 'hand') { g.got++; AU.sfx('catch'); g.msg = g.got < g.need ? 'One of Felix\'s pages!' : ''; g.msgT = 1.2; }
        else if (p.kind === 'blank') { AU.sfx('paper'); g.msg = 'Just a Ministry leaflet: KEEP IT TIDY.'; g.msgT = 1.6; }
        else { AU.sfx('burn'); jack.stun = 0.8; shake(5, 0.3); g.msg = 'Ow. An ember.'; g.msgT = 1.2; }
      }
      if (p.y > ground - 6) { p.st = 'burn'; p.life = 0; if (p.kind === 'hand') AU.sfx('burn'); }
    } else if (p.st === 'burn' && p.life > 0.6) p.st = 'gone';
    if (p.x < 700 || p.x > 2000) p.st = 'gone';
  }
  g.pages = g.pages.filter(p => p.st !== 'gone');
  if (g.got >= g.need) { const r = g.res; GAME.cp = null; mode = 'play'; AU.sfx('name'); r(); }
}
function cpDraw(c, t) {
  const g = GAME.cp; if (!g) return;
  for (const p of g.pages) {
    c.save(); c.translate(p.x, p.y); c.rotate(p.rot);
    if (p.kind === 'ember') { const gr = c.createRadialGradient(0, 0, 1, 0, 0, 16); gr.addColorStop(0, '#fff'); gr.addColorStop(0.4, 'rgba(255,200,160,0.9)'); gr.addColorStop(1, 'rgba(255,120,80,0)'); c.fillStyle = gr; c.beginPath(); c.arc(0, 0, 16, 0, 7); c.fill(); }
    else {
      const a = p.st === 'burn' ? 1 - p.life / 0.6 : 1; c.globalAlpha = a;
      wrect(c, -16, -20, 32, 40); ink(c, p.st === 'burn' ? '#6a5a4a' : P.white, 2.5);
      if (p.kind === 'hand') { c.strokeStyle = P.ink2; c.lineWidth = 1.5; for (let i = 0; i < 6; i++) { c.beginPath(); c.moveTo(-11, -13 + i * 6); for (let x = -11; x < 11; x += 3) c.lineTo(x, -13 + i * 6 + Math.sin(x * 1.3 + i * 2) * 1.4); c.stroke(); } }
      else { textC(c, 'TIDY', 0, -2, 9, P.pinkD); }
    }
    c.restore();
  }
}
function cpHud(c) {
  const g = GAME.cp; if (!g) return;
  c.save();
  c.font = '22px Limelight, serif'; c.textAlign = 'center'; c.textBaseline = 'middle';
  const s = 'FELIX\'S PAGES  ' + g.got + ' / ' + g.need, w = c.measureText(s).width + 40;
  c.fillStyle = P.paper; c.strokeStyle = P.ink; c.lineWidth = 3; c.beginPath(); c.rect(VW / 2 - w / 2, 18, w, 38); c.fill(); c.stroke();
  c.fillStyle = P.ink; c.fillText(s, VW / 2, 38);
  if (g.msgT > 0) { c.globalAlpha = Math.min(1, g.msgT * 2); c.font = '17px "Special Elite", monospace'; c.fillStyle = P.paper; c.fillText(g.msg, VW / 2, 78); }
  c.restore();
}

/* ---------------- the chase ---------------- */
function G_chase(cfg) {
  return new Promise(async res => {
    await goScene(cfg.scene, 150, 1);
    const Lg = LOGIC[cfg.scene];
    mode = 'chase'; AU.setMood('chase');
    GAME.ch = { Lg, rm: { x: -240, st: 'stalk', t: 0, glow: 0, face: 1, walk: 0, moving: false, dur: 2.6 }, caught: 0, check: 150, res, lock: false, keep: cfg.scene === 'stacks', crumbs: [] };
    hint('RUN! Hide when his eyes glow.');
  });
}
GAME.hideAt = wx => { const ch = GAME.ch; if (!ch) return null; return ch.Lg.hides.find(h => Math.abs(h.x - wx) < 62) || null; };
GAME.toggleHide = (force) => {
  const ch = GAME.ch; if (!ch || ch.lock) return;
  if (jack.hidden) { jack.hidden = false; AU.sfx('hide'); return; }
  const h = ch.Lg.hides.find(h => Math.abs(h.x - jack.x) < 75);
  if (h) { jack.hidden = h; jack.x = h.x; jack.target = null; AU.sfx('hide'); ch.check = Math.max(ch.check, h.x); }
  else if (!force) hint('Nothing to hide behind here.');
};
function chUpdate(dt) {
  const ch = GAME.ch, rm = ch.rm, Lg = ch.Lg;
  for (const k of ch.crumbs) { k.x += k.vx * dt; k.y += k.vy * dt; k.vy += 600 * dt; k.l -= dt; }
  ch.crumbs = ch.crumbs.filter(k => k.l > 0);
  if (ch.done) { if (ch.keep) { rm.x += (jack.x - 110 - rm.x) * Math.min(1, dt * 2); rm.face = 1; rm.reach = 1; } return; }
  if (ch.lock) return;
  // walking out of a hiding place with the keys or stick
  if (jack.hidden && (keys.a || keys.d || keys.arrowleft || keys.arrowright || (ptr.down && ptr.hold))) jack.hidden = false;
  if (jack.hidden) jack.target = null;
  const easy = ch.caught >= 3 ? 1 : 0, spd = easy ? 62 : 82;
  const dx = jack.x - rm.x, dist = Math.abs(dx);
  rm.t += dt;
  if (rm.st === 'stalk') {
    const goal = jack.hidden ? jack.hidden.x - 160 : jack.x;
    const d = goal - rm.x;
    if (Math.abs(d) > 6) { rm.x += Math.sign(d) * spd * dt; rm.walk += spd * dt / 15; rm.moving = true; rm.face = Math.sign(d); } else rm.moving = false;
    if (rm.t > rm.dur) {
      rm.t = 0; rm.moving = false;
      if (!jack.hidden && dist > 430) { spawnCrumbs(rm.x, 30); rm.x = clamp(jack.x - 300, 60, Lg.w - 100); spawnCrumbs(rm.x, 30); AU.sfx('squeak', { n: 3 }); flash(P.pink, 0.15); }
      rm.st = 'warn'; rm.face = jack.x >= rm.x ? 1 : -1; AU.sfx('squeak', { n: 4 }); AU.sfx('heart');
    }
  } else if (rm.st === 'warn') {
    rm.glow = Math.min(1, rm.t / (easy ? 1.5 : 1.1));
    if (rm.t > (easy ? 1.5 : 1.1)) { rm.st = 'sweep'; rm.t = 0; AU.sfx('whoosh'); }
  } else if (rm.st === 'sweep') {
    rm.glow = 1;
    const rel = (jack.x - rm.x) * rm.face;
    if (!jack.hidden && rel > -20 && rel < 540) { caught(); return; }
    if (rm.t > 1.3) { rm.t = 0; rm.glow = 0; rm.st = jack.hidden ? 'search' : 'stalk'; rm.dur = (easy ? 3.2 : 2.2) + Math.random() * 1.3; }
  } else if (rm.st === 'search') {
    if (rm.t < 1.4) { const goal = (jack.hidden ? jack.hidden.x : jack.x) - 130; const d = goal - rm.x; if (Math.abs(d) > 6) { rm.x += Math.sign(d) * 45 * dt; rm.walk += 45 * dt / 15; rm.moving = true; } }
    else if (rm.t < 2.4) { rm.x -= 170 * dt; rm.walk += 170 * dt / 15; rm.moving = true; rm.face = 1; }
    else { rm.st = 'stalk'; rm.t = 0; rm.dur = (easy ? 3.4 : 2.4) + Math.random() * 1.2; }
  }
  if (!jack.hidden && dist < 46) { caught(); return; }
  if (Math.random() < dt * 3) spawnCrumbs(rm.x, 1);
  // the way out
  if (jack.x >= Lg.exitX - 24 && !jack.hidden) {
    ch.done = true; jack.target = null;
    const r = ch.res;
    if (!ch.keep) { GAME.ch = null; mode = 'play'; }
    else { mode = 'play'; ch.exitBlank = true; jack.x = Lg.exitX - 30; }
    AU.setMood('none'); r();
  }
}
function spawnCrumbs(x, n) { const ch = GAME.ch; if (!ch) return; for (let i = 0; i < n; i++) ch.crumbs.push({ x: x + (Math.random() - 0.5) * 40, y: scene.ground - 280 + Math.random() * 60, vx: (Math.random() - 0.5) * 120, vy: -Math.random() * 120, l: 0.8 + Math.random() * 0.6 }); }
async function caught() {
  const ch = GAME.ch; ch.lock = true; ch.caught++;
  AU.sfx('caught'); FX.scareK = 1; shake(12, 0.6); jack.target = null;
  await sleep(1000);
  await tween('blackK', 1, 0.25);
  jack.x = ch.check; jack.hidden = false; jack.face = 1;
  const rm = ch.rm; rm.x = Math.max(-200, ch.check - 460); rm.st = 'stalk'; rm.t = 0; rm.glow = 0; rm.dur = 3.2;
  await tween('blackK', 0, 0.35);
  hint(ch.caught >= 3 ? 'He\'s slowing down. Or you\'re getting better at this. Run, hide when his eyes glow.' : 'He rubbed you out... almost. Hide when his eyes start to glow.');
  ch.lock = false;
}
function chDrawBehind(c, t) {
  const ch = GAME.ch; if (!ch) return;
  const g = scene.ground;
  for (const h of ch.Lg.hides) {
    if (h.type === 'curtain') curtainDraw(c, h.x - 55, g, 110, 260, '#5a2c34', t, jack.hidden === h ? 4 : 1);
    else if (h.type === 'wardrobe') wardrobeDraw(c, h.x - 55, g);
    else if (h.type === 'nook') { wrect(c, h.x - 50, g - 300, 100, 300); ink(c, '#141110', 3); curtainDraw(c, h.x - 48, g, 96, 290, '#3e3a33', t, 1); }
    else if (h.type === 'desk') { wrect(c, h.x - 70, g - 110, 140, 18); ink(c, '#4a3d32', 3); wrect(c, h.x - 64, g - 92, 128, 92); ink(c, '#3a2f27', 3); }
  }
  // the exit
  const ex = ch.Lg.exitX;
  if (ch.exitBlank) { wrect(c, ex - 40, g - 230, 80, 230); ink(c, P.pink, 3); drawSmudge(c, ex, g - 120, t); }
  else { doorDraw(c, ex - 40, g, 80, 230, { glass: 1, text: 'EXIT', col: '#3a2f27' }); }
}
function chDraw(c, t) {
  const ch = GAME.ch; if (!ch) return;
  const g = scene.ground, rm = ch.rm;
  // the peeking eyes of a hidden detective
  if (jack.hidden) {
    const h = jack.hidden, y = h.type === 'desk' ? g - 100 : g - 190;
    c.fillStyle = P.white; c.strokeStyle = P.ink; c.lineWidth = 2;
    for (const dx of [-8, 8]) { c.beginPath(); c.ellipse(h.x + 30 + dx, y, 6, 8, 0, 0, 7); c.fill(); c.stroke(); c.fillStyle = P.ink; c.beginPath(); c.arc(h.x + 30 + dx - 2, y + 1, 3, 0, 7); c.fill(); c.fillStyle = P.white; }
  }
  // beam
  if (rm.st === 'sweep' || (rm.st === 'warn' && rm.glow > 0.6)) {
    const a = rm.st === 'sweep' ? 0.28 + Math.sin(t * 30) * 0.05 : 0.1;
    const ey = g - 300 * 1, x0 = rm.x + rm.face * 10;
    const gr = c.createLinearGradient(x0, 0, x0 + rm.face * 540, 0); gr.addColorStop(0, 'rgba(255,150,195,' + a + ')'); gr.addColorStop(1, 'rgba(255,150,195,0)');
    c.fillStyle = gr; c.beginPath(); c.moveTo(x0, ey); c.lineTo(x0 + rm.face * 540, g - 420); c.lineTo(x0 + rm.face * 540, g + 10); c.closePath(); c.fill();
  }
  drawRubber(c, { x: rm.x, y: g, face: rm.face, walk: rm.walk, moving: rm.moving, t, glow: rm.glow, reach: rm.reach });
  c.fillStyle = P.pink;
  for (const k of ch.crumbs) c.fillRect(k.x, k.y, 4, 3);
}
function chHud(c) {
  const ch = GAME.ch; if (!ch || ch.done) return;
  // he is behind you: a pink glow at the edge of the screen, brighter when he's close or about to look
  const rsx = ch.rm.x - cam;
  if (rsx < 0) {
    const k = clamp(1 - (-rsx) / 500, 0.15, 1) * (rmWarn() ? 1 : 0.6);
    const g = c.createLinearGradient(0, 0, 90, 0); g.addColorStop(0, 'rgba(243,143,179,' + (0.55 * k) + ')'); g.addColorStop(1, 'rgba(243,143,179,0)');
    c.fillStyle = g; c.fillRect(0, 0, 90, VH);
    c.font = '15px "Special Elite", monospace'; c.textAlign = 'left'; c.fillStyle = 'rgba(255,220,232,' + (0.4 + k * 0.6) + ')'; c.fillText('◄ squeak', 10, VH * 0.5);
  }
  const prog = clamp((jack.x - 150) / (ch.Lg.exitX - 150), 0, 1), w = Math.min(420, VW * 0.5);
  c.save();
  c.fillStyle = 'rgba(232,223,202,0.9)'; c.strokeStyle = P.ink; c.lineWidth = 3;
  c.fillRect(VW / 2 - w / 2, 20, w, 14); c.strokeRect(VW / 2 - w / 2, 20, w, 14);
  c.fillStyle = P.ink2; c.fillRect(VW / 2 - w / 2, 20, w * prog, 14);
  c.font = '14px "Special Elite", monospace'; c.textAlign = 'center'; c.fillStyle = P.paper;
  c.fillText(ch.Lg.exitLabel + ' →', VW / 2, 52);
  // hide prompt
  const h = ch.Lg.hides.find(h => Math.abs(h.x - jack.x) < 75);
  if (h || jack.hidden) {
    const sx = (jack.hidden ? jack.hidden.x : h.x) - cam, label = jack.hidden ? 'HIDDEN · move to leave' : 'HIDE';
    c.font = '17px "Special Elite", monospace'; const tw = c.measureText(label).width + 26;
    c.fillStyle = rmWarn() ? P.pinkL : P.paper; c.strokeStyle = P.ink; c.lineWidth = 3;
    c.beginPath(); c.rect(sx - tw / 2, scene.ground - 330, tw, 30); c.fill(); c.stroke();
    c.fillStyle = P.ink; c.fillText(label, sx, scene.ground - 314);
  }
  c.restore();
}
function rmWarn() { const ch = GAME.ch; return ch && (ch.rm.st === 'warn' || ch.rm.st === 'sweep'); }

/* ---------------- the card catalogue ---------------- */
const FIRST = ['Henk', 'Greta', 'Paul', 'Anna', 'Otto', 'Lotte', 'Jan', 'Mia', 'Karl', 'Elsa', 'Wim', 'Rosa', 'Bram', 'Ilse', 'Dirk', 'Nora', 'Lars', 'Vera', 'Sem', 'Tess', 'Max', 'Fien'];
const JOBS = ['baker', 'tram conductor', 'typist', 'butcher', 'nurse', 'clockmaker', 'student', 'milkman', 'seamstress', 'bank clerk', 'pharmacist', 'postman', 'florist', 'plumber'];
const STATUS = ['TIDY', 'TIDY', 'TIDY', 'TIDY. Reports smudges promptly.', 'TIDY. Attends every festival.', 'UNDER REVIEW. Asks questions.', 'TIDY. Listens to the radio nightly.'];
const SURN = { A: ['Aalders', 'Ambacht'], B: ['Bakker', 'Bos'], C: ['Claes', 'Coster'], D: ['Dekker', 'Drost'], E: ['Eeman', 'Engel'], F: ['Fokker', 'Faber'], G: ['Groot', 'Gans'], H: ['Hendriks', 'Hol'], I: ['Ingels', 'Iske'], J: ['Jansen', 'Jager'], K: ['Kok', 'Kuiper'], L: ['Lindt', 'Laan'], M: ['Meijer', 'Mol'], N: ['Nagel', 'Noort'], O: ['Oost', 'Olde'], P: ['Pel', 'Post'], Q: ['Quist'], R: ['Ruiter', 'Roos'], S: ['Smit', 'Stam'], T: ['Tol', 'Teeuw'], U: ['Uyl', 'Ummels'], V: ['Vos', 'Veen'], W: ['Wit', 'Wolf'], X: ['Xander'], Y: ['Ypma'], Z: ['Zwart', 'Zijl'] };
function catalogueData() {
  const r = rng(77), D = {};
  for (const L of Object.keys(SURN)) {
    D[L] = SURN[L].map(s => { const f = FIRST[r() * FIRST.length | 0], j = JOBS[r() * JOBS.length | 0], st = STATUS[r() * STATUS.length | 0]; return { n: s.toUpperCase() + ', ' + f.toUpperCase(), text: f + ' ' + s + '. ' + j[0].toUpperCase() + j.slice(1) + '. Status: ' + st + '.' }; });
  }
  const blank = (n, id) => ({ n, blank: 1, id });
  const add = (L, e) => { D[L].push(e); D[L].sort((a, b) => a.n < b.n ? -1 : 1); };
  add('G', blank('GREY, FELIX', 'felix'));
  add('G', { n: 'GREY, ROSA', run: async () => { await N('GREY, ROSA. 9 Canal Street. Married: NO. Children: NO. Habits: sets the table for two.'); await N('Status: SCHEDULED. TUESDAY.'); await N('Scheduled. Like a dentist\'s appointment.'); F.rosa_card = 1; } });
  add('K', { n: 'KLEIN, ADA', id: 'klein', run: async () => {
    await N('KLEIN, ADA. The card is blank. Pink, rubbed thin as a moth\'s wing.');
    if (F.key) { await N('The tape where the key was is still there.'); return; }
    if (F.keynote) { AU.sfx('pickup'); await N('And behind it, taped to the back of the drawer where the Ministry would never look, a small brass key.'); F.key = 1; await hint('Felix\'s desk drawer is at the far right.'); }
    else { await N('Something small rattles behind it, taped to the drawer. A key. I pocketed it without knowing what for. Old habits.'); F.key = 1; }
  } });
  add('Q', { n: 'QUILL, JACK', run: async () => {
    if (F.quill_card) { await N('QUILL, JACK. Finder, first class. Memory corrected, at own request. I didn\'t need to read it again. I read it again.'); return; }
    F.quill_card = 1; music('dread');
    await N('QUILL, JACK. My own card. My photograph, younger.');
    await N('Occupation: Ministry Finder, first class. Commendations: forty-one.');
    await N('Resigned. Memory corrected, at own request.');
    await N('I read it three times. In the photograph I looked like a man who slept fine.');
    music('archive');
  } });
  add('T', { n: 'TABULUS, ARNO', text: 'TABULUS, ARNO. Head Registrar. Reliable. Status: FLAGGED. Knows where everything is.' });
  add('S', blank('STERN, ABEL', 'stern')); add('S', blank('SILBER, OTTO', 'otto')); add('S', blank('SANDER, LEO', 'sander'));
  add('M', blank('MARKOWSKI, LENA', 'twins')); add('M', blank('MARKOWSKI, PIM', 'twins'));
  add('W', blank('WINTER, SAUL', 'winter'));
  add('B', blank('BLOOM, AUGUST', 'bloom')); add('B', blank('BRANDT, IDA', 'ida'));
  add('V', blank('VOSS, EZRA', 'voss')); add('V', blank('VEGA, TOMAS', 'vega'));
  add('V', F.broadcast ? blank('VELVET, VIC', 'vic') : { n: 'VELVET, VIC', text: 'VELVET, VIC. Announcer. Reliable. Status: TIDY. Very tidy.' });
  add('H', blank('HAAS, BENNO', 'haas')); add('O', blank('ODE, JOSEPHINE', 'ode')); add('D', blank('DUSEK, KAREL', 'dusek'));
  add('L', blank('LEDERER, HANNA', 'lederer')); add('R', blank('ROOS, MAGDA', 'roos'));
  add('A', { n: 'ARCHER, NELL', text: 'ARCHER, NELL. Ministry typist. Fast, neat. Status: TIDY. Has never made a mistake.' });
  add('P', { n: 'PRIM, OSWALD', text: 'PRIM, OSWALD. Festival master. Enthusiastic. Status: TIDY, and loud about it.' });
  return D;
}
function G_catalogue() {
  return new Promise(res => {
    const box = $('#catalogue'), letters = box.querySelector('.letters'), list = box.querySelector('.cards');
    const DATA = catalogueData();
    letters.innerHTML = ''; list.innerHTML = '<p class="cathint">Pick a drawer.</p>';
    let busyCat = false;
    const openDrawer = L => {
      AU.sfx('drawer');
      list.innerHTML = '<p class="cathint">DRAWER ' + L + '</p>';
      DATA[L].forEach(e => {
        const b = document.createElement('button'); b.className = 'btn card' + (e.blank ? ' pinkcard' : ''); b.textContent = e.n;
        b.onclick = async () => {
          if (busyCat) return; busyCat = true; box.classList.add('reading'); AU.sfx('paper');
          if (e.run) await e.run();
          else if (e.blank) {
            await N(e.n + '. Blank. Pink, rubbed thin.');
            if (e.id && hasName(e.id)) await N('I knew the name now. The card didn\'t.');
          } else await N(e.text);
          busyCat = false; box.classList.remove('reading'); if (usingPad) b.focus();
        };
        list.appendChild(b);
      });
      if (usingPad) setTimeout(() => { const b = list.querySelector('button'); if (b) b.focus(); }, 50);
    };
    Object.keys(DATA).forEach(L => { const b = document.createElement('button'); b.className = 'btn let'; b.textContent = L; b.onclick = () => { if (!busyCat) openDrawer(L); }; letters.appendChild(b); });
    GAME.closeCatalogue = () => { if (busyCat) return; hideOverlay('catalogue'); GAME.closeCatalogue = null; res(); };
    box.querySelector('.close').onclick = () => GAME.closeCatalogue && GAME.closeCatalogue();
    showOverlay('catalogue');
    if (F.keynote && !F.key) hint('The first name in Felix\'s ledger: open your JOURNAL if you forgot it.');
  });
}

/* ---------------- the finale: say their names ---------------- */
function G_sayNames() {
  return new Promise(res => {
    const box = $('#namesGame'), list = box.querySelector('.ledger'), btn = box.querySelector('.say');
    const ids = NAME_ORDER.filter(hasName);
    list.innerHTML = NAME_ORDER.map(id => hasName(id) ? '<li data-id="' + id + '">' + esc(NAMES[id].n) + '</li>' : '<li class="lost">· · · rubbed out · · ·</li>').join('');
    let i = 0, going = false;
    const rm = actors.rubber, per = 0.85 / GOOD_AT;
    GAME.crumbs = [];
    btn.textContent = ids.length ? 'SAY THE NEXT NAME' : 'I... DON\'T HAVE ANY';
    const finish = async () => {
      hideOverlay('namesGame');
      // the others
      if (F.broadcast) {
        await N('And then, from far below, faint at first: voices. A thousand People\'s Receivers, tuned to the one station. The city was saying the names back.');
        for (const [who, id] of [['widow', ids[0]], ['tab', ids[Math.min(2, ids.length - 1)]], ['vic', ids[Math.min(4, ids.length - 1)]]]) if (id) { burst(14); await say(who, NAMES[id].n + '.', { quick: 1, far: 1 }); }
        await shrink(3);
      }
      if (F.mira) {
        setActor('mira', { x: 160, face: 1, def: { id: 'mira' } }); await walkTo('mira', 900);
        await say('mira', 'Mister! I followed the squeak. I brought people. And the frog book.');
        await N('Behind her, people. A baker. Two students. Hilde, who had told on everybody, looking like she had never been so frightened or so sure.');
        burst(20); await shrink(2);
      }
      if (F.negatives) {
        await N('And under a floorboard on Canal Street, a box of negatives kept every face Otto had ever been ordered to remove. You can\'t rub out a negative. It\'s already the opposite of a picture.');
        burst(14); await shrink(2);
      }
      const s = strength();
      if (s >= GOOD_AT) {
        AU.sfx('squeak', { n: 8 }); shake(10, 0.8);
        await tweenK(0.12, 1.4);
        await endingGood();
      } else await endingBack();
      res();
    };
    const shrink = async (units) => { const to = Math.max(0.3, (rm.k || 1) - units * per); await tweenK(to, 0.6); };
    const tweenK = (to, sec) => new Promise(r => { const from = rm.k || 1, t0 = performance.now(); const st = () => { const k = Math.min(1, (performance.now() - t0) / (sec * 1000)); rm.k = from + (to - from) * k; k < 1 ? requestAnimationFrame(st) : r(); }; st(); });
    btn.onclick = async () => {
      if (going) return;
      if (i >= ids.length) { going = true; await finish(); return; }
      going = true; btn.disabled = true;
      const id = ids[i++], li = list.querySelector('li[data-id="' + id + '"]'); if (li) { li.classList.add('said'); li.scrollIntoView({ block: 'nearest' }); }
      AU.sfx('nameSay'); burst(10); AU.sfx('squeak', { n: 2 });
      const p = shrink(1);
      await TTS.speak(NAMES[id].n.replace(/^DR\. /, 'Doctor ').replace(/^COMMISSIONER /, 'Commissioner ') + '.', 'jack', {});
      await p;
      going = false; btn.disabled = false;
      btn.textContent = i >= ids.length ? 'THAT\'S ALL I HAVE' : 'SAY THE NEXT NAME';
      if (usingPad) btn.focus();
    };
    showOverlay('namesGame');
    hint('Say every name you kept. Each one wears him down.');
  });
}
function burst(n) { const rm = actors.rubber; if (!rm) return; for (let i = 0; i < n; i++) GAME.crumbs.push({ x: rm.x + (Math.random() - 0.5) * 60, y: scene.ground - 330 * (rm.k || 1) + Math.random() * 60, vx: (Math.random() - 0.5) * 260, vy: -Math.random() * 260, l: 1 + Math.random() }); }

/* ---------------- hooks into the core ---------------- */
GAME.update = dt => {
  if (mode === 'catch' && GAME.cp) cpUpdate(dt);
  if (GAME.ch) chUpdate(dt);
  if (GAME.crumbs) { for (const k of GAME.crumbs) { k.x += k.vx * dt; k.y += k.vy * dt; k.vy += 700 * dt; k.l -= dt; } GAME.crumbs = GAME.crumbs.filter(k => k.l > 0 && k.y < scene.ground + 4); }
  if (scene && scene.id !== 'stacks' && GAME.ch && GAME.ch.done) GAME.ch = null;
};
GAME.drawBehind = (c, t) => { if (GAME.ch) chDrawBehind(c, t); };
GAME.draw = (c, t) => {
  if (GAME.cp) cpDraw(c, t);
  if (GAME.ch) chDraw(c, t);
  if (GAME.crumbs) { c.fillStyle = P.pink; for (const k of GAME.crumbs) { c.fillRect(k.x, k.y, 5, 4); } }
};
GAME.hud = c => { if (GAME.cp) cpHud(c); if (GAME.ch) chHud(c); };
