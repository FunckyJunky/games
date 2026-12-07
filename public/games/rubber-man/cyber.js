'use strict';
/* =====================================================================
   CYBER: Inkwell City wired up. Glitches (erasure shows as a broken
   frame), the Ministry's monsters (Watchers, Hounds, the Card Wraith),
   neon, holograms, drones, the Tabulator, synth in the band.
   Loaded last; hooks into core/art/audio without rewriting them.
   ===================================================================== */
const CYAN = '#4ff0ff', CYAN_A = a => 'rgba(79,240,255,' + a + ')', PINK_A = a => 'rgba(243,143,179,' + a + ')';
const CY = { k: 0, pulse: 0, pulseT: 0, base: 0, prox: 0 };

/* =====================================================================
   GLITCH
   ===================================================================== */
function glitch(amount, sec = 0.5) {
  if (amount > CY.pulse) { CY.pulse = amount; CY.pulseT = sec; CY.pulse0 = amount; CY.pulseS = sec; }
  if (amount > 0.3 && AU.on) AU.sfx('glitch', { k: amount });
}
const GC = document.createElement('canvas'), gcx = GC.getContext('2d');    // a copy of the frame to tear up
const GT = document.createElement('canvas'), gtx = GT.getContext('2d');    // a tinted copy for colour fringes
CY.update = function (dt) {
  if (CY.pulseT > 0) { CY.pulseT -= dt; CY.pulse = CY.pulse0 * Math.max(0, CY.pulseT / CY.pulseS); } else CY.pulse = 0;
  let base = scene && scene.L.glitch || 0;
  if (scene && scene.id === 'ministry') base = 0.1;
  if (GAME.ch && GAME.ch.rm && mode === 'chase') { const d = Math.abs(GAME.ch.rm.x - jack.x); base = Math.max(base, clamp(1 - d / 600, 0, 1) * 0.45 + (GAME.ch.rm.st === 'sweep' ? 0.3 : 0)); }
  if (lensOn) base = Math.max(base, lensHeat * 0.35);
  if (FX.scareK > 0) base = Math.max(base, FX.scareK);
  if (D.on && D.who === 'rubber') base = Math.max(base, 0.22);
  base = Math.max(base, MON.prox * 0.45);
  const want = Math.min(1, Math.max(base, CY.pulse));
  CY.k += (want - CY.k) * Math.min(1, dt * 10);
  if (CY.k > 0.25 && Math.random() < dt * CY.k * 2.5 && AU.on) AU.sfx('glitch', { k: CY.k * 0.6, quiet: 1 });
};
CY.draw = function (c) {
  const k = CY.k;
  if (k < 0.04 || !SET.fx && k < 0.5) return;
  const W = cv.width, H = cv.height, R = Math.random;
  if (GC.width !== W || GC.height !== H) { GC.width = W; GC.height = H; }
  c.save(); c.setTransform(1, 0, 0, 1, 0, 0);
  gcx.globalCompositeOperation = 'copy'; gcx.drawImage(cv, 0, 0);
  // colour fringes: a cyan copy one way, a pink copy the other
  if (k > 0.18) {
    const gw = W >> 1, gh = H >> 1;
    if (GT.width !== gw || GT.height !== gh) { GT.width = gw; GT.height = gh; }
    const off = (4 + k * 22) * SC * (R() < 0.5 ? 1 : -1);
    for (const [col, dir] of [['#00ffff', 1], ['#ff3c96', -1]]) {
      gtx.globalCompositeOperation = 'copy'; gtx.drawImage(GC, 0, 0, gw, gh);
      gtx.globalCompositeOperation = 'multiply'; gtx.fillStyle = col; gtx.fillRect(0, 0, gw, gh);
      c.globalCompositeOperation = 'screen'; c.globalAlpha = Math.min(0.55, k * 0.7);
      c.drawImage(GT, off * dir, (R() - 0.5) * k * 6 * SC, W, H);
    }
    c.globalCompositeOperation = 'source-over'; c.globalAlpha = 1;
  }
  // torn slices
  const n = Math.round(k * 9 * (0.4 + R()));
  for (let i = 0; i < n; i++) {
    const h = (3 + R() * 26 * (0.5 + k)) * SC, y = R() * (H - h), dx = (R() - 0.5) * k * 90 * SC;
    c.drawImage(GC, 0, y, W, h, dx, y, W, h);
  }
  // corrupt blocks
  const nb = Math.round(k * 7 * R());
  for (let i = 0; i < nb; i++) {
    const bw = (10 + R() * 70) * SC, bh = (4 + R() * 26) * SC, x = R() * W, y = R() * H;
    if (R() < 0.55) c.drawImage(GC, R() * W, R() * H, bw, bh, x, y, bw, bh);
    else { c.fillStyle = [CYAN_A(0.5), PINK_A(0.55), 'rgba(245,239,224,0.5)', 'rgba(0,0,0,0.7)'][R() * 4 | 0]; c.fillRect(x, y, bw, bh); }
  }
  // a rolling bright band
  if (k > 0.3) { const y = fr(T * 0.9) * H; c.fillStyle = 'rgba(200,255,255,' + (k * 0.08) + ')'; c.fillRect(0, y, W, 18 * SC); }
  // pixelated band
  if (k > 0.45 && R() < 0.35) {
    const bh = (20 + R() * 60) * SC, y = R() * (H - bh), s = 0.08;
    c.imageSmoothingEnabled = false;
    gtx.globalCompositeOperation = 'copy'; gtx.imageSmoothingEnabled = false;
    gtx.drawImage(GC, 0, y, W, bh, 0, 0, W * s, bh * s);
    c.drawImage(GT, 0, 0, W * s, bh * s, 0, y, W, bh);
    c.imageSmoothingEnabled = true;
  }
  c.restore();
};
/* subtitles glitch too */
const JUNK = '█▓▒░#@%&$/\\<>?¤§';
CY.txtK = () => (CY.k > 0.3 ? CY.k : 0) + (D.who === 'rubber' ? 0.25 : 0);
CY.corrupt = function (s) {
  const k = CY.txtK(); if (!k || !s) return s;
  const a = s.split(''), n = Math.ceil(a.length * k * 0.05 * Math.random());
  for (let i = 0; i < n; i++) { const j = Math.random() * a.length | 0; if (a[j] !== ' ') a[j] = JUNK[Math.random() * JUNK.length | 0]; }
  return a.join('');
};

/* =====================================================================
   MONSTERS
   Watchers: brass eyes on propellers, wired to the Hall of Records. If
   their beam finds you, they call the Hounds. Hounds: dogs made of
   paper, every slip a neighbour's report. The Card Wraith: the files
   themselves. The lens shows what they are made of, and they come apart.
   ===================================================================== */
const MONSTERS = {
  street:   { when: () => F.ch === 'ch1' && F.street_intro, list: [{ t: 'watcher', x0: 540, x1: 1160 }, { t: 'watcher', x0: 1460, x1: 2060, y: -320 }] },
  square:   { when: () => F.square_intro && F.ida_talk, list: [{ t: 'watcher', x0: 260, x1: 1000 }, { t: 'hound', x: 1960 }, { t: 'hound', x: 2320 }] },
  lobby:    { when: () => F.lobby_intro, list: [{ t: 'hound', x: 820, skin: 'static' }] },
  archive:  { when: () => F.archive_intro, list: [{ t: 'watcher', x0: 280, x1: 1000 }, { t: 'wraith', x: 1500 }] },
  ministry: { when: () => F.min_intro, list: [{ t: 'watcher', x0: 380, x1: 1380 }, { t: 'watcher', x0: 900, x1: 1650, y: -350 }] },
};
const MON = { list: [], debris: [], ink: 3, inv: 0, kb: 0, prox: 0, def: null, alive: false };
MON.spawn = function (id) {
  MON.list = []; MON.debris = []; MON.ink = 3; MON.inv = 0; MON.kb = 0; MON.prox = 0;
  MON.def = MONSTERS[id] || null;
  if (!MON.def) return;
  for (const d of MON.def.list) {
    const m = Object.assign({ t: d.t, x: d.x0 != null ? (d.x0 + d.x1) / 2 : d.x, hx: d.x, st: 'idle', dir: Math.random() < 0.5 ? 1 : -1, prog: 0, phase: Math.random() * 6, alarm: 0, cool: 0, hp: 1 }, d);
    m.home = m.x; MON.list.push(m);
  }
};
function monActive() { return MON.def && MON.def.when() && mode === 'play'; }
function eyeOf(m, ground) { return [m.x, ground + (m.y || -300) + Math.sin(T * 2 + m.phase) * 8]; }
MON.update = function (dt) {
  for (const p of MON.debris) { p.x += p.vx * dt; p.y += p.vy * dt; p.vy += (p.paper ? 120 : 600) * dt; p.vx *= p.paper ? 0.985 : 1; p.r += p.vr * dt; p.l -= dt; }
  MON.debris = MON.debris.filter(p => p.l > 0);
  MON.prox = 0;
  if (!scene || !monActive()) return;
  const ground = scene.ground, roam = freeRoam();
  if (MON.inv > 0) MON.inv -= dt;
  // knockback from a hit
  if (MON.kb) { jack.x = clamp(jack.x + MON.kb * dt, scene.L.bounds[0], scene.L.bounds[1]); MON.kb *= Math.pow(0.02, dt); if (Math.abs(MON.kb) < 10) MON.kb = 0; }
  const lx = jack.x + jack.face * 85, ly = ground - 150, LR = 175;
  for (const m of MON.list) {
    if (m.st === 'dead') continue;
    const d = Math.abs(m.x - jack.x);
    if (m.t !== 'watcher') MON.prox = Math.max(MON.prox, clamp(1 - d / 420, 0, 1));
    if (!roam) continue;                                  // the world holds its breath during talk and menus
    // the lens undoes them
    const my = m.t === 'watcher' ? eyeOf(m, ground)[1] : m.t === 'wraith' ? ground - 150 : ground - 50;
    const inLens = lensOn && Math.hypot(m.x - lx, my - ly) < LR * 0.9;
    if (inLens) { m.prog += dt / (m.t === 'watcher' ? 0.8 : 1.0); m.shiver = 1; if (m.prog >= 1) { dissolve(m); continue; } }
    else { m.prog = Math.max(0, m.prog - dt * 0.6); m.shiver = 0; }
    m.phase += dt;
    if (m.t === 'watcher') {
      if (!inLens) { m.x += m.dir * 58 * dt; if (m.x > m.x1) m.dir = -1; if (m.x < m.x0) m.dir = 1; }
      m.cool -= dt; m.alarm = Math.max(0, m.alarm - dt);
      const [ex, ey] = eyeOf(m, ground);
      const a = Math.PI / 2 + Math.sin(m.phase * 0.9) * 0.55, hw = 0.2;
      m.beam = a;
      const tx = jack.x - ex, ty = ground - 100 - ey, ang = Math.atan2(ty, tx);
      if (!inLens && m.cool <= 0 && Math.abs(ang - a) < hw && Math.hypot(tx, ty) < 520) spotted(m);
    } else {
      if (inLens) continue;
      const sp = m.t === 'wraith' ? 120 : 150;
      if (m.st === 'idle') {
        m.x = m.home + Math.sin(m.phase * 0.6) * 60; m.dir = Math.cos(m.phase * 0.6) > 0 ? 1 : -1;
        if (d < (m.t === 'wraith' ? 300 : 340)) { m.st = 'hunt'; AU.sfx(m.t === 'wraith' ? 'rustle' : 'growl'); const k = m.t === 'wraith' ? 'wraith' : 'hound'; if (!F['tut_' + k]) monsterTut(k, m); }
      } else if (m.st === 'hunt') {
        m.dir = Math.sign(jack.x - m.x) || 1; m.x += m.dir * sp * dt;
        if (d < 46 && MON.inv <= 0) { hitJack(m); m.st = 'back'; m.t0 = 1.1; }
        if (d > 900) m.st = 'idle', m.home = m.x;
      } else if (m.st === 'back') {
        m.x -= m.dir * sp * 0.8 * dt; m.t0 -= dt; if (m.t0 <= 0) m.st = 'hunt';
      }
    }
  }
  MON.list = MON.list.filter(m => m.st !== 'dead');
};
function spotted(m) {
  m.alarm = 2; m.cool = 5;
  AU.sfx('alarm'); glitch(0.55, 0.6);
  // call a Hound from the dark at the edge of the screen
  const hounds = MON.list.filter(x => x.t === 'hound' && x.st !== 'dead');
  if (hounds.length < 2) {
    const fromLeft = jack.x - cam > VW / 2;
    const x = clamp(fromLeft ? cam - 60 : cam + VW + 60, scene.L.bounds[0] - 100, scene.L.bounds[1] + 100);
    MON.list.push({ t: 'hound', x, home: x, st: 'hunt', dir: fromLeft ? 1 : -1, prog: 0, phase: 0, cool: 0, spawned: 1 });
  }
  if (!F.tut_watch) monsterTut('watch', m);
}
function hitJack(m) {
  MON.inv = 1.6; MON.ink--; jack.stun = 0.55;
  MON.kb = (jack.x >= m.x ? 1 : -1) * 380;
  AU.sfx('hit'); glitch(0.95, 0.7); shake(9, 0.4); flash(PINK_A(1), 0.25);
  if (MON.ink <= 0) runScript(async () => {
    glitch(1, 1.4); await tween('blackK', 1, 0.5);
    MON.ink = 3; jack.x = scene.L.bounds[0] + 60; jack.face = 1; MON.kb = 0;
    MON.list = MON.list.filter(x => !x.spawned);
    MON.list.forEach(x => { if (x.t !== 'watcher') { x.st = 'idle'; x.x = x.home = x.hx != null ? x.hx : x.x; } });
    await sleep(300); await tween('blackK', 0, 0.6);
    hint('The city glitched you back to where you came in. Hold the LENS on a monster to undo it.');
  });
}
function dissolve(m) {
  m.st = 'dead'; AU.sfx('dissolve'); glitch(0.4, 0.35); flash(CYAN_A(1), 0.12);
  const ground = scene.ground, cy = m.t === 'watcher' ? eyeOf(m, ground)[1] : m.t === 'wraith' ? ground - 150 : ground - 50;
  for (let i = 0; i < (m.t === 'watcher' ? 18 : 26); i++) MON.debris.push({ x: m.x + (Math.random() - 0.5) * 60, y: cy + (Math.random() - 0.5) * 40, vx: (Math.random() - 0.5) * 260, vy: -60 - Math.random() * 200, r: Math.random() * 6, vr: (Math.random() - 0.5) * 8, l: 1.4 + Math.random() * 1.2, paper: m.t !== 'watcher', gear: m.t === 'watcher' });
  if (!F['undo_' + m.t]) { F['undo_' + m.t] = 1; runScript(() => monsterLore(m.t)); }
  else hint({ watcher: 'Another Watcher cracked open: YOU ARE BEING WATCHED, on a little card. Nothing else inside.', hound: 'Paper. Reports. "The man upstairs listens to foreign stations." Gone.', wraith: 'Index cards, falling like snow.' }[m.t]);
}
async function monsterTut(k, m) {
  F['tut_' + k] = 1;
  runScript(async () => {
    focus(m.x); await wait(500);
    if (k === 'watch') {
      await N('A Watcher. The Ministry hangs them over every street now: a brass eye on two little propellers, with a cable running all the way back to the Hall of Records.');
      await N('They don\'t arrest anybody. They just call the Hounds.');
    } else if (k === 'wraith') {
      await N('Something came out of the drawers. Not a man. A flock of index cards, turning in the air around two pink eyes.');
      await N('A Card Wraith. It isn\'t looking for anybody in particular. It\'s looking for everybody.');
    } else {
      await N('A Hound. Low, quick, the colour of old newspaper, with a growl like a page being torn out of a book.');
      await N('Nobody ever saw one being made. Everybody helped.');
    }
    focus(null);
    await hint('Hold the LENS on a monster. The lens shows what it is made of, and it comes apart. Keep out of the Watchers\' blue beams.');
  });
}
async function monsterLore(t) {
  if (t === 'hound') {
    await N('Under the lens the Hound came apart like wet paper. That\'s all it ever was. Paper.');
    await N('Reports, hundreds of them, in neat handwriting. The woman in flat four hums old songs. The baker keeps a photograph of someone. The man upstairs listens to foreign stations.');
    await N('Neighbours, writing to the Ministry about neighbours. The Ministry never needed many policemen. It had a city full of pens.');
  } else if (t === 'watcher') {
    await N('The Watcher\'s eye cracked under the lens. Inside: no camera. No film. Just a little printed card. YOU ARE BEING WATCHED.');
    await N('It never needed to see anything. It only needed you to believe it could.');
  } else {
    await N('The cards fell like snow. Name, address, habits, faith, a little photograph. Every one of them a person, filed.');
    await N('In the wrong hands, a filing cabinet has teeth.');
  }
}

/* ---------- drawing the monsters ---------- */
MON.draw = function (c, t) {
  if (!scene) return;
  const ground = scene.ground;
  if (monActive()) for (const m of MON.list) {
    const sh = m.shiver ? (Math.random() - 0.5) * 6 : 0;
    c.save(); c.translate(sh, 0);
    if (m.t === 'watcher') drawWatcher(c, m, ground, t);
    else if (m.t === 'wraith') drawWraith(c, m, ground, t);
    else drawHound(c, m, ground, t);
    c.restore();
    if (m.prog > 0.02) {
      const cy = m.t === 'watcher' ? eyeOf(m, ground)[1] : m.t === 'wraith' ? ground - 150 : ground - 60;
      c.strokeStyle = CYAN; c.lineWidth = 4; c.beginPath(); c.arc(m.x, cy, 52, -Math.PI / 2, -Math.PI / 2 + m.prog * Math.PI * 2); c.stroke();
    }
  }
  for (const p of MON.debris) {
    c.save(); c.globalAlpha = Math.min(1, p.l); c.translate(p.x, p.y); c.rotate(p.r);
    if (p.gear) { c.fillStyle = P.brass; c.strokeStyle = P.ink; c.lineWidth = 1.5; c.beginPath(); c.arc(0, 0, 5, 0, 7); c.fill(); c.stroke(); }
    else { c.fillStyle = P.white; c.strokeStyle = P.ink; c.lineWidth = 1; c.fillRect(-7, -5, 14, 10); c.strokeRect(-7, -5, 14, 10); c.fillStyle = P.ink2; c.fillRect(-5, -2, 10, 1); c.fillRect(-5, 1, 7, 1); }
    c.restore();
  }
};
function drawWatcher(c, m, ground, t) {
  const [x, y] = eyeOf(m, ground), al = m.alarm > 0;
  // the cable back to the Hall
  c.strokeStyle = P.ink; c.lineWidth = 3; c.beginPath(); c.moveTo(x, y - 24); c.quadraticCurveTo(x - m.dir * 120, y - 120, x - m.dir * 40, -20); c.stroke();
  // beam
  const a = m.beam || Math.PI / 2, hw = 0.2, L = 560;
  const g = c.createRadialGradient(x, y, 10, x, y, L); g.addColorStop(0, al ? PINK_A(0.35) : CYAN_A(0.28)); g.addColorStop(1, al ? PINK_A(0) : CYAN_A(0));
  c.fillStyle = g; c.beginPath(); c.moveTo(x, y); c.lineTo(x + Math.cos(a - hw) * L, y + Math.sin(a - hw) * L); c.lineTo(x + Math.cos(a + hw) * L, y + Math.sin(a + hw) * L); c.closePath(); c.fill();
  // arms + propellers
  for (const s of [-1, 1]) {
    strokeLine(c, x + s * 18, y - 10, x + s * 46, y - 20, 4);
    const sp = Math.abs(Math.sin(t * 40 + s));
    wellipse(c, x + s * 46, y - 26, 22 * sp + 4, 3, 8); ink(c, 'rgba(230,225,210,0.6)', 1.5);
    c.fillStyle = (fr(t * 1.3 + s * 0.3) < 0.2) ? '#ff4060' : '#3a1418'; c.beginPath(); c.arc(x + s * 46, y - 20, 3, 0, 7); c.fill();
  }
  // brass body, one big eye
  wellipse(c, x, y, 26, 24, 14); ink(c, P.brass, 3);
  for (let i = 0; i < 6; i++) { c.fillStyle = P.brassD; c.beginPath(); c.arc(x + Math.cos(i) * 19, y + Math.sin(i) * 17, 1.6, 0, 7); c.fill(); }
  const ex = x + Math.cos(a) * 6, ey = y + Math.sin(a) * 6;
  wellipse(c, ex, ey, 14, 14, 12); ink(c, P.ink, 2.5);
  const gl = c.createRadialGradient(ex, ey, 1, ex, ey, 12); gl.addColorStop(0, '#fff'); gl.addColorStop(0.35, al ? P.pink : CYAN); gl.addColorStop(1, al ? 'rgba(201,80,122,0.4)' : 'rgba(20,120,140,0.4)');
  c.fillStyle = gl; c.beginPath(); c.arc(ex, ey, 10, 0, 7); c.fill();
  if (al) { c.font = '13px "Special Elite", monospace'; c.textAlign = 'center'; c.fillStyle = P.pink; c.fillText('SMUDGE REPORTED', x, y - 46); }
}
function drawHound(c, m, ground, t) {
  const x = m.x, run = m.st === 'hunt' || m.st === 'back', ph = t * (run ? 14 : 4) + m.phase, f = m.dir || 1;
  c.save(); c.translate(x, ground); c.scale(f, 1);
  const st = m.skin === 'static';
  // ghost copies: the glitch shadow
  for (const [col, ox] of [[CYAN_A(0.35), -5], [PINK_A(0.35), 5]]) { c.save(); c.translate(ox + (Math.random() - 0.5) * 3, 0); c.fillStyle = col; c.beginPath(); c.ellipse(0, -52, 58, 24, 0, 0, 7); c.fill(); c.restore(); }
  // legs: jagged static lines
  for (let i = 0; i < 4; i++) {
    const lx = -38 + i * 24, sw = Math.sin(ph + i * 1.7) * (run ? 12 : 3);
    c.strokeStyle = P.ink; c.lineWidth = 5; c.beginPath(); c.moveTo(lx, -40); c.lineTo(lx + sw * 0.5 + 4, -20); c.lineTo(lx + sw, -2); c.stroke();
  }
  // body made of paper slips
  wsmooth(c, [-62, -50, -40, -76, 10, -80, 46, -66, 62, -52, 40, -34, -20, -32, -56, -38]); ink(c, st ? '#2a2a2e' : '#d8cfb6', 3);
  if (st) { c.save(); c.clip(); c.fillStyle = GRAIN[(T * 30 | 0) % 3]; c.globalAlpha = 1; c.fillRect(-70, -90, 140, 70); c.fillStyle = CYAN_A(0.25); c.fillRect(-70, -90, 140, 70); c.restore(); }
  else {
    const r = rng(m.home | 0 || 3);
    for (let i = 0; i < 9; i++) { c.save(); c.translate(-46 + r() * 90, -70 + r() * 30); c.rotate((r() - 0.5) * 1.2); c.fillStyle = r() < 0.5 ? P.white : P.paper; c.strokeStyle = P.ink2; c.lineWidth = 1.2; c.fillRect(-11, -6, 22, 12); c.strokeRect(-11, -6, 22, 12); c.fillStyle = P.ink2; c.fillRect(-8, -2, 15, 1); c.fillRect(-8, 2, 10, 1); c.restore(); }
  }
  // tail
  strokeLine(c, -60, -54, -86, -78 + Math.sin(ph) * 8, 4);
  // head
  wsmooth(c, [40, -70, 70, -86, 96, -74, 104, -58, 86, -44, 56, -46]); ink(c, st ? '#2a2a2e' : '#e8dfca', 3);
  wpoly(c, [62, -86, 70, -104, 78, -84]); ink(c, P.ink2, 2);
  // pink eyes, paper teeth
  const g = c.createRadialGradient(82, -70, 1, 82, -70, 14); g.addColorStop(0, '#fff'); g.addColorStop(0.4, P.pink); g.addColorStop(1, PINK_A(0)); c.fillStyle = g; c.beginPath(); c.arc(82, -70, 14, 0, 7); c.fill();
  c.fillStyle = P.ink; for (let i = 0; i < 4; i++) { c.beginPath(); c.moveTo(70 + i * 8, -50); c.lineTo(74 + i * 8, -42 - (m.st === 'hunt' ? Math.abs(Math.sin(ph)) * 5 : 0)); c.lineTo(78 + i * 8, -50); c.fill(); }
  c.restore();
}
function drawWraith(c, m, ground, t) {
  const cx = m.x, cy = ground - 150 + Math.sin(t * 2) * 12;
  c.save();
  const g = c.createRadialGradient(cx, cy, 5, cx, cy, 110); g.addColorStop(0, 'rgba(20,10,16,0.6)'); g.addColorStop(1, 'rgba(20,10,16,0)'); c.fillStyle = g; c.beginPath(); c.arc(cx, cy, 110, 0, 7); c.fill();
  for (let i = 0; i < 22; i++) {
    const a = t * (1.2 + (i % 3) * 0.4) + i * 2.4, r = 30 + (i % 5) * 14;
    c.save(); c.translate(cx + Math.cos(a) * r * 1.3, cy + Math.sin(a) * r * 0.8); c.rotate(a * 1.7);
    c.fillStyle = i % 4 ? P.paper : '#f7c6d8'; c.strokeStyle = P.ink; c.lineWidth = 1.5; c.fillRect(-12, -8, 24, 16); c.strokeRect(-12, -8, 24, 16);
    c.fillStyle = P.ink2; c.fillRect(-9, -4, 16, 1.2); c.fillRect(-9, 0, 12, 1.2); c.fillRect(-9, 4, 14, 1.2);
    c.restore();
  }
  for (const dx of [-12, 12]) { const e = c.createRadialGradient(cx + dx, cy, 1, cx + dx, cy, 12); e.addColorStop(0, '#fff'); e.addColorStop(0.4, P.pink); e.addColorStop(1, PINK_A(0)); c.fillStyle = e; c.beginPath(); c.arc(cx + dx, cy, 12, 0, 7); c.fill(); }
  c.restore();
}

/* ink drops: your health against the monsters */
CY.hud = function (c) {
  if (!monActive()) return;
  c.save();
  for (let i = 0; i < 3; i++) {
    const x = 26 + i * 26, y = portraitMode ? 118 : 74, full = i < MON.ink;
    c.beginPath(); c.moveTo(x, y - 13); c.quadraticCurveTo(x + 10, y, x + 9, y + 4); c.arc(x, y + 4, 9, 0, Math.PI); c.quadraticCurveTo(x - 10, y, x, y - 13);
    if (full) { c.fillStyle = P.ink; c.fill(); c.strokeStyle = P.paper; c.lineWidth = 2.5; c.stroke(); c.fillStyle = CYAN_A(0.9); c.beginPath(); c.arc(x - 3, y + 2, 3, 0, 7); c.fill(); }
    else { c.setLineDash([3, 3]); c.strokeStyle = 'rgba(232,223,202,0.35)'; c.lineWidth = 1.5; c.stroke(); c.setLineDash([]); }
  }
  c.restore();
};
/* the lens gets a scanner readout */
CY.lensHud = function (c, lx, ly, R) {
  c.save();
  c.strokeStyle = CYAN_A(0.7); c.lineWidth = 2;
  for (let i = 0; i < 12; i++) { const a = i / 12 * Math.PI * 2 + T * 0.4; c.beginPath(); c.moveTo(lx + Math.cos(a) * (R - 16), ly + Math.sin(a) * (R - 16)); c.lineTo(lx + Math.cos(a) * (R - 6), ly + Math.sin(a) * (R - 6)); c.stroke(); }
  c.beginPath(); c.moveTo(lx - 14, ly); c.lineTo(lx + 14, ly); c.moveTo(lx, ly - 14); c.lineTo(lx, ly + 14); c.stroke();
  c.font = '12px "Special Elite", monospace'; c.fillStyle = CYAN; c.textAlign = 'center';
  let best = 0; for (const k in ghostProg) best = Math.max(best, ghostProg[k] || 0); for (const m of MON.list) best = Math.max(best, m.prog || 0);
  c.fillText(best > 0.02 ? 'READING ' + Math.round(best * 100) + '%' : 'INK LENS · SCANNING', lx, ly + R - 26);
  c.restore();
};

/* =====================================================================
   THE CITY, WIRED
   ===================================================================== */
function wrapArt(id, part, fn) { const A = SCENE_ART[id]; if (!A) return; const old = A[part]; A[part] = function (c, a, b) { const r = old ? old.call(this, c, a, b) : undefined; fn(c, a, b); return r; }; }
function neon(c, text, x, y, size, col, t, opts = {}) {
  const on = opts.steady || fr(t * (0.13 + (x % 7) * 0.01) + x * 0.001) > 0.04;
  c.save();
  c.font = size + 'px Limelight, Georgia, serif'; c.textAlign = 'center'; c.textBaseline = 'middle';
  if (opts.vertical) {
    const chars = text.split(''); const dy = size * 1.05;
    chars.forEach((ch, i) => { const yy = y + i * dy; if (on) { c.shadowColor = col; c.shadowBlur = 16; c.fillStyle = col; } else { c.shadowBlur = 0; c.fillStyle = 'rgba(80,60,70,0.6)'; } c.fillText(ch, x, yy); });
  } else {
    if (on) { c.shadowColor = col; c.shadowBlur = 18; c.fillStyle = col; } else c.fillStyle = 'rgba(80,60,70,0.6)';
    c.fillText(text, x, y);
    if (on) { c.shadowBlur = 0; c.fillStyle = 'rgba(255,255,255,0.55)'; c.fillText(text, x, y); }
  }
  c.restore();
  return on;
}
function signBoard(c, x, y, w, h) { wrect(c, x, y, w, h); ink(c, '#141012', 3); strokeLine(c, x + 10, y, x + 10, y - 20, 2); strokeLine(c, x + w - 10, y, x + w - 10, y - 20, 2); }
function cables(c, x0, x1, y, seed, sag = 40) {
  const r = rng(seed);
  for (let i = 0; i < 4; i++) {
    const a = x0 + r() * (x1 - x0) * 0.3, b = a + 300 + r() * 500, ya = y + r() * 60, yb = y + r() * 60;
    c.strokeStyle = 'rgba(10,8,7,0.9)'; c.lineWidth = 2; c.beginPath(); c.moveTo(a, ya); c.quadraticCurveTo((a + b) / 2, Math.max(ya, yb) + sag + r() * 30, b, yb); c.stroke();
    x0 = b - 100;
  }
}
function drones(c, t, w, n = 3, yy = 60) {
  for (let i = 0; i < n; i++) {
    const x = ((t * (30 + i * 9) + i * 700) % (w + 400)) - 200, y = yy + i * 26 + Math.sin(t + i) * 6;
    c.fillStyle = '#0d0b0a'; c.beginPath(); c.ellipse(x, y, 10, 4, 0, 0, 7); c.fill(); c.fillRect(x - 16, y - 4, 32, 2);
    c.fillStyle = fr(t * 1.7 + i * 0.3) < 0.25 ? '#ff4060' : CYAN_A(0.8); c.beginPath(); c.arc(x, y + 3, 2, 0, 7); c.fill();
    if (i === 0) { const g = c.createLinearGradient(x, y, x, y + 300); g.addColorStop(0, CYAN_A(0.14)); g.addColorStop(1, CYAN_A(0)); c.fillStyle = g; c.beginPath(); c.moveTo(x - 3, y); c.lineTo(x + 3, y); c.lineTo(x + 50, y + 300); c.lineTo(x - 50, y + 300); c.fill(); }
  }
}
function hologram(c, x, y, s, t, text) {
  if (fr(t * 0.11) < 0.03) return;                 // drops out now and then
  c.save(); c.translate(x + (fr(t * 7) < 0.06 ? (Math.random() - 0.5) * 30 : 0), y); c.scale(s, s);
  c.globalAlpha = 0.55 + Math.sin(t * 9) * 0.08;
  const g = c.createLinearGradient(0, 150, 0, -80); g.addColorStop(0, CYAN_A(0.25)); g.addColorStop(1, CYAN_A(0)); c.fillStyle = g; c.beginPath(); c.moveTo(-20, 150); c.lineTo(20, 150); c.lineTo(80, -60); c.lineTo(-80, -60); c.fill();
  c.strokeStyle = CYAN; c.lineWidth = 3; c.fillStyle = CYAN_A(0.18);
  c.beginPath(); c.moveTo(-40, 50); c.lineTo(-44, -30); c.lineTo(-20, -56); c.lineTo(40, -68); c.lineTo(44, -36); c.lineTo(40, 50); c.closePath(); c.fill(); c.stroke();
  c.fillStyle = CYAN; c.beginPath(); c.ellipse(-16, -14, 7, 11, 0, 0, 7); c.fill();
  c.lineWidth = 4; c.beginPath(); c.moveTo(10, -16); c.lineTo(26, -20); c.stroke();
  c.beginPath(); c.moveTo(-24, 16); c.quadraticCurveTo(0, 34, 28, 12); c.stroke();
  c.beginPath(); c.moveTo(-20, 58); c.lineTo(0, 52); c.lineTo(20, 58); c.lineTo(20, 72); c.lineTo(0, 66); c.lineTo(-20, 72); c.closePath(); c.stroke();
  c.fillStyle = CYAN_A(0.12); for (let yy = -70; yy < 90; yy += 6) c.fillRect(-60, yy + (t * 30 % 6), 120, 2);
  if (text) { c.font = '15px Limelight, serif'; c.textAlign = 'center'; c.fillStyle = CYAN; c.fillText(text, 0, 104); }
  c.restore();
}
function steam(c, x, ground, t) { for (let i = 0; i < 6; i++) { const k = fr(t * 0.3 + i / 6); c.fillStyle = 'rgba(200,200,205,' + (0.12 * (1 - k)) + ')'; c.beginPath(); c.arc(x + Math.sin(i * 3 + t) * 20 * k, ground - k * 200, 14 + k * 40, 0, 7); c.fill(); } }
function ticker(c, x, y, w, text, t, col = CYAN) {
  c.save(); wrect(c, x - 6, y - 16, w + 12, 30); ink(c, '#0c0a0a', 3); c.beginPath(); c.rect(x, y - 14, w, 26); c.clip();
  c.font = '16px "Special Elite", monospace'; c.fillStyle = col; c.shadowColor = col; c.shadowBlur = 8; c.textBaseline = 'middle';
  const tw = c.measureText(text).width + 60, off = (t * 70) % tw;
  for (let k = -1; k < 3; k++) c.fillText(text, x + w - off + k * tw - tw, y);
  c.restore();
}

/* ---- street ---- */
wrapArt('street', 'bg', (c, W) => {
  cables(c, 0, W, 40, 3); cables(c, 400, W, 70, 9, 60);
  signBoard(c, 250, 120, 44, 180); signBoard(c, 800, 150, 130, 50); signBoard(c, 1440, 118, 160, 44);
  for (const x of [120, 760, 1360, 1900]) { wrect(c, x, 30, 26, 18); ink(c, '#3a3530', 2); strokeLine(c, x + 13, 30, x + 13, 0, 2); }       // rooftop antennas
  wrect(c, 1290, 466, 40, 14); ink(c, '#2a2622', 2);     // steam grate
});
wrapArt('street', 'dyn', (c, t) => {
  drones(c, t, 2500, 3, 40);
  if (neon(c, 'HOTEL', 272, 140, 30, P.pink, t, { vertical: 1 })) { c.fillStyle = PINK_A(0.12); c.beginPath(); c.ellipse(272, 505, 30, 6, 0, 0, 7); c.fill(); }
  if (neon(c, 'JAZZ', 865, 175, 32, CYAN, t)) { c.fillStyle = CYAN_A(0.1); c.beginPath(); c.ellipse(865, 510, 60, 6, 0, 0, 7); c.fill(); }
  neon(c, 'CINEMA', 1520, 140, 28, fr(t * 0.5) < 0.5 ? P.pink : CYAN, t);
  if (F.ch === 'ch1' || mode === 'title') hologram(c, 1830, 150, 1, t, 'A CLEAN PAGE IS A HAPPY PAGE');
  steam(c, 1310, 470, t);
});
/* ---- square ---- */
wrapArt('square', 'bg', (c, W) => { cables(c, 0, W, 30, 5); signBoard(c, 60, 108, 220, 46); });
wrapArt('square', 'dyn', (c, t) => {
  drones(c, t, 2700, 4, 30);
  neon(c, 'CLEAN PAGES', 170, 132, 30, P.pink, t);
  hologram(c, 2010, 96, 1.15, t, 'TONIGHT WE TIDY');
});
/* ---- office: a drone passes the window ---- */
wrapArt('office', 'dyn', (c, t) => {
  const k = fr(t * 0.045); if (k > 0.25) return;
  c.save(); c.beginPath(); c.rect(320, 80, 200, 200); c.clip();
  const x = 300 + k / 0.25 * 260, y = 150;
  c.fillStyle = '#0a0808'; c.beginPath(); c.ellipse(x, y, 14, 6, 0, 0, 7); c.fill(); c.fillRect(x - 22, y - 6, 44, 3);
  const g = c.createLinearGradient(x, y, x, y + 140); g.addColorStop(0, CYAN_A(0.5)); g.addColorStop(1, CYAN_A(0)); c.fillStyle = g; c.beginPath(); c.moveTo(x - 4, y); c.lineTo(x + 4, y); c.lineTo(x + 50, y + 140); c.lineTo(x - 50, y + 140); c.fill();
  c.restore();
});
/* ---- hall: an exit sign that hums ---- */
wrapArt('hall', 'dyn', (c, t) => { wrect(c, 1250, 150, 76, 30); ink(c, '#111', 2); neon(c, 'EXIT', 1288, 166, 20, '#7dffb0', t); });
/* ---- lobby ---- */
wrapArt('lobby', 'dyn', (c, t) => { ticker(c, 120, 60, 520, 'NOTHING HAPPENED TODAY ★ NOTHING IS MISSING ★ ONE CITY ONE VOICE ★ REPORT ALL SMUDGES ★', t); neon(c, 'WINK', 1000, 70, 34, P.pink, t); });
/* ---- booth: an oscilloscope that listens to the voice ---- */
wrapArt('booth', 'dyn', (c, t) => {
  const x = 800, y = 330, w = 80, h = 40;
  wrect(c, x - 4, y - 4, w + 8, h + 8); ink(c, '#0b0b0b', 3);
  c.strokeStyle = CYAN; c.lineWidth = 2; c.shadowColor = CYAN; c.shadowBlur = 6; c.beginPath();
  const amp = talkingNow ? 14 : 2;
  for (let i = 0; i <= w; i += 2) { const yy = y + h / 2 + Math.sin(i * 0.35 + t * 20) * amp * Math.sin(i / w * Math.PI) * (0.5 + Math.random() * 0.5); i ? c.lineTo(x + i, yy) : c.moveTo(x + i, yy); }
  c.stroke(); c.shadowBlur = 0;
});
/* ---- archive: the Tabulator ---- */
wrapArt('archive', 'bg', (c, W) => {
  // big punch-card machine
  wrect(c, 360, 250, 290, 225); ink(c, '#d9d3c4', 3.5);
  wrect(c, 372, 262, 266, 70); ink(c, '#bfb7a6', 2.5);
  textC(c, 'TABULATOR', 505, 350, 20, P.ink);
  for (let i = 0; i < 4; i++) { wrect(c, 380 + i * 64, 372, 52, 70); ink(c, '#3b3530', 2.5); }
  wrect(c, 600, 196, 90, 60); ink(c, '#cfc7b5', 3);          // card hopper
  for (let i = 0; i < 5; i++) { wrect(c, 608, 200 - i * 4, 74, 12); ink(c, '#efe6cf', 1.2); }
  for (let i = 0; i < 6; i++) strokeLine(c, 380 + i * 50, 250, 340 + i * 70, 20, 2.5, '#151210');   // cables into the ceiling
});
wrapArt('archive', 'dyn', (c, t) => {
  for (let i = 0; i < 14; i++) { const on = fr(t * (1.3 + (i % 4) * 0.7) + i * 0.29) < 0.5; c.fillStyle = on ? (i % 3 ? CYAN : P.pink) : '#3a3530'; c.beginPath(); c.arc(388 + i * 18, 280 + (i % 2) * 14, 4, 0, 7); c.fill(); }
  // dial needles
  for (let i = 0; i < 3; i++) { const cx = 420 + i * 80, cy = 312; c.strokeStyle = P.ink; c.lineWidth = 2; c.beginPath(); c.arc(cx, cy, 13, Math.PI, 0); c.stroke(); const a = Math.PI + 0.5 + Math.abs(Math.sin(t * 3 + i)) * 2; c.beginPath(); c.moveTo(cx, cy); c.lineTo(cx + Math.cos(a) * 11, cy + Math.sin(a) * 11); c.stroke(); }
  // cards flying through the sorter
  for (let i = 0; i < 6; i++) { const k = fr(t * 0.8 + i / 6); c.save(); c.translate(640 - k * 260, 236 + Math.sin(k * Math.PI) * -30); c.rotate(-0.3 + k * 0.6); c.fillStyle = '#efe6cf'; c.strokeStyle = P.ink; c.lineWidth = 1; c.fillRect(-14, -7, 28, 14); c.strokeRect(-14, -7, 28, 14); c.fillStyle = P.ink; for (let j = 0; j < 5; j++) c.fillRect(-10 + j * 5, -3 + (j % 2) * 4, 2, 3); c.restore(); }
});
/* ---- ministry: the eye on the wall, falling letters ---- */
wrapArt('ministry', 'mid', (c) => { wrect(c, 1010, 400, 110, 10); ink(c, '#fff', 2.5); strokeLine(c, 1022, 410, 1022, 480, 4); strokeLine(c, 1108, 410, 1108, 480, 4); });
wrapArt('ministry', 'dyn', (c, t) => {
  // falling letters being erased
  c.font = '16px "Special Elite", monospace'; c.textAlign = 'center';
  for (let i = 0; i < 16; i++) {
    const x = 140 + i * 118, k = fr(t * (0.12 + (i % 5) * 0.03) + i * 0.37);
    for (let j = 0; j < 8; j++) { const y = 20 + (k * 520 + j * 22) % 470; c.fillStyle = PINK_A((1 - j / 8) * 0.45); c.fillText(String.fromCharCode(65 + ((i * 7 + j * 3 + (t * 4 | 0)) % 26)), x, y); }
  }
  // the eye
  const ex = 1240, ey = 120, look = clamp((jack.x - ex) / 600, -1, 1);
  c.save(); c.strokeStyle = CYAN_A(0.75); c.lineWidth = 3; c.beginPath(); c.moveTo(ex - 90, ey); c.quadraticCurveTo(ex, ey - 64, ex + 90, ey); c.quadraticCurveTo(ex, ey + 64, ex - 90, ey); c.stroke();
  c.fillStyle = CYAN_A(0.25); c.beginPath(); c.arc(ex + look * 40, ey, 28, 0, 7); c.fill(); c.stroke();
  c.fillStyle = CYAN_A(0.8); c.beginPath(); c.arc(ex + look * 46, ey, 10, 0, 7); c.fill(); c.restore();
  for (let i = 0; i < 3; i++) {                     // floating wireframe cubes
    const cx = 300 + i * 600, cy = 110 + Math.sin(t + i) * 14, s = 26, a = t * 0.5 + i;
    c.strokeStyle = CYAN_A(0.4); c.lineWidth = 1.5;
    const P3 = []; for (let k = 0; k < 8; k++) { const x = (k & 1 ? 1 : -1) * s, y = (k & 2 ? 1 : -1) * s, z = (k & 4 ? 1 : -1) * s; const rx = x * Math.cos(a) - z * Math.sin(a), rz = x * Math.sin(a) + z * Math.cos(a); P3.push([cx + rx + rz * 0.3, cy + y + rz * 0.2]); }
    for (const [p, q] of [[0, 1], [2, 3], [4, 5], [6, 7], [0, 2], [1, 3], [4, 6], [5, 7], [0, 4], [1, 5], [2, 6], [3, 7]]) { c.beginPath(); c.moveTo(P3[p][0], P3[p][1]); c.lineTo(P3[q][0], P3[q][1]); c.stroke(); }
  }
});

/* =====================================================================
   SOUND: glitches, alarms, growls, and a synth in the band
   ===================================================================== */
const _sfx = AU.sfx;
AU.sfx = function (id, o = {}) {
  if (!AU.on || AU.ctx.state !== 'running') return;
  const c = AU.ctx, t = c.currentTime + 0.01, D = AU.fx, R = Math.random;
  switch (id) {
    case 'glitch': {
      if (AU._gl && c.currentTime - AU._gl < 0.08) return; AU._gl = c.currentTime;
      const n = 3 + (R() * 5 | 0), v = (o.quiet ? 0.025 : 0.06) * (0.5 + (o.k || 0.5));
      for (let i = 0; i < n; i++) { const tt = t + i * (0.018 + R() * 0.03); AU.osc('square', 200 + R() * 2400, tt, 0.02 + R() * 0.03, D, v, 0.001); if (R() < 0.5) AU.noise(tt, 0.02, 'highpass', 3000, 1, v * 1.4, D); }
      return;
    }
    case 'alarm': for (let i = 0; i < 4; i++) AU.osc('square', i % 2 ? 660 : 880, t + i * 0.14, 0.12, D, 0.05, 0.002); return;
    case 'growl': { const x = AU.noise(t, 0.7, 'bandpass', 180, 3, 0.4, D, AU.brown); const l = c.createOscillator(), lg = c.createGain(); l.frequency.value = 24; lg.gain.value = 0.3; l.connect(lg); lg.connect(x.g.gain); l.start(t); l.stop(t + 0.8); AU.sfx('paper'); return; }
    case 'hit': _sfx('caught'); AU.sfx('glitch', { k: 1 }); return;
    case 'dissolve': _sfx('paper'); _sfx('rustle'); [72, 76, 79, 83, 88].forEach((m, i) => { const x = AU.osc('triangle', mtof(m), t + i * 0.05, 0.4, D, 0.05); x.g.connect(AU.verbIn); }); return;
  }
  _sfx(id, o);
  if (id === 'squeak') glitch(0.3, 0.3);
};
// a synth arpeggio over the band, through an echo
const _tick16 = AU.tick16;
AU.tick16 = function (t, s) {
  _tick16(t, s);
  const m = AU.mood;
  if (!['noir', 'radio', 'archive', 'chase', 'tense', 'white'].includes(m)) return;
  if (!AU.dly) {
    const c = AU.ctx; AU.dly = c.createDelay(1); AU.dly.delayTime.value = 60 / 74 * 0.75;
    const fb = c.createGain(); fb.gain.value = 0.38; const lp = c.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 1800;
    AU.dly.connect(lp); lp.connect(fb); fb.connect(AU.dly); lp.connect(AU.music); AU.arpBus = c.createGain(); AU.arpBus.gain.value = 1; AU.arpBus.connect(AU.music); AU.arpBus.connect(AU.dly);
  }
  const prog = m === 'radio' ? PROG.radio : PROG.noir, ch = prog[AU.bar % 4];
  const every = m === 'chase' ? 1 : 2, prob = m === 'white' ? 0.25 : m === 'chase' ? 0.9 : 0.55;
  if (s % every === 0 && Math.random() < prob) {
    const n = ch[(s / every | 0) % 4] + (m === 'white' ? 36 : 24) - (m === 'chase' ? 12 : 0);
    const c = AU.ctx, o = c.createOscillator(), f = c.createBiquadFilter(), g = c.createGain();
    o.type = m === 'white' ? 'sine' : 'square'; o.frequency.value = mtof(n);
    f.type = 'lowpass'; f.frequency.setValueAtTime(m === 'chase' ? 2200 : 1300, t); f.frequency.exponentialRampToValueAtTime(400, t + 0.2);
    AU.env(g, t, 0.003, m === 'chase' ? 0.035 : 0.022, 0.22);
    o.connect(f); f.connect(g); g.connect(AU.arpBus); o.start(t); o.stop(t + 0.3);
  }
  if (m === 'noir' && s === 0 && AU.bar % 4 === 0) AU.pad(t, [ch[0] - 12, ch[2]], 5, 0.018, 'sawtooth', 600);
};

/* =====================================================================
   HOOKS into the engine
   ===================================================================== */
const _loadScene = loadScene;
loadScene = function (id, x, face, opts) { _loadScene(id, x, face, opts); MON.spawn(id); };
const _scare = scare;
scare = function (k = 1) { glitch(1, 0.9); return _scare(k); };
const _getName = getName;
getName = async function (id) { if (!hasName(id) && NAMES[id]) glitch(0.6, 0.5); return _getName(id); };
const _goScene = goScene;
goScene = async function (id, x, face, opts) { glitch(0.35, 0.3); return _goScene(id, x, face, opts); };
window.CY = CY; window.MON = MON;
