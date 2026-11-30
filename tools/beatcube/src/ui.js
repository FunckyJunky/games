// ===== ui: the phone screen =====
const $ = s => document.querySelector(s);
const gr = () => (ensureAudio(), E.G);
function h(tag, at, ...kids) {
  const e = document.createElement(tag);
  for (const k in at || {}) { const v = at[k]; if (v === undefined || v === null || v === false) continue; if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k === 'class') e.className = v; else if (k === 'style') e.style.cssText = v; else if (k === 'text') e.textContent = v; else e.setAttribute(k, v === true ? '' : v); }
  for (const c of kids.flat()) if (c !== null && c !== undefined && c !== false) e.append(c.nodeType ? c : document.createTextNode(c));
  return e;
}
const TNAME = { beat: 'BEAT', bass: 'BASS', chords: 'CHORDS', melody: 'MELODY' };
let COL = {};
function readColors() { const cs = getComputedStyle(document.documentElement); for (const k of ['bg', 'panel', 'line', 'fg', 'dim', 'beat', 'bass', 'chords', 'melody']) COL[k] = cs.getPropertyValue('--' + k).trim(); }
function toast(msg, ms = 2600, act) {
  const t = $('#toast'); t.textContent = ''; t.append(h('span', {}, msg));
  if (act) t.append(h('button', { class: 'tact', onclick: e => { e.stopPropagation(); t.classList.remove('on'); act[1](); } }, act[0]));
  t.classList.toggle('act', !!act); t.classList.add('on'); clearTimeout(toast.k); toast.k = setTimeout(() => t.classList.remove('on'), ms);
}
const vibrate = ms => { try { navigator.vibrate && navigator.vibrate(ms); } catch (e) {} };
let saveT = 0; function autosave() { clearTimeout(saveT); saveT = setTimeout(() => store.set('current', serialize(A.P)), 400); }
function changed() { update(A.P); renderTop(); renderCards(); autosave(); }

// ---------------------------------------------------------------------------------------- top bar and cards
function renderTop() {
  const P = A.P;
  $('#bpmV').textContent = (Math.round(P.bpm * 10) / 10).toString();
  $('#keyV').textContent = keyShort(P.key); $('#keyS').textContent = P.keyAuto ? 'KEY · AUTO' : 'KEY';
  $('#meterV').textContent = P.meter + '/4'; $('#meterS').textContent = P.bars + (P.bars === 1 ? ' BAR' : ' BARS') + (P.spb === 3 ? ' · 3s' : '');
  $('#play').textContent = E.playing ? '■' : '▶'; $('#play').classList.toggle('on', E.playing);
  $('#songName').textContent = P.name;
}
function cardSub(t) {
  const P = A.P, T = P[t];
  if (t === 'beat') return `${P.beat.styleAuto ? 'AUTO ' : ''}${STYLES[P.beat.style].name} · ${KITS[P.beat.kit]} KIT · ${P.beat.src === 'STYLE' ? 'STYLE' : P.beat.info || 'HEARD'}${P.beat.src === 'MIX' ? '+STYLE' : ''}${P.beat.varied ? ' · VARIED' : ''}`;
  if (t === 'bass') return `${T.sound === 'AUTO' ? 'AUTO ' : ''}${T.soundNow}${T.notes.length ? ' · ' + T.notes.length + ' NOTES' : ''}${T.made ? ' · ' + T.made : ''}${T.varied ? '+VARIED' : ''}`;
  if (t === 'chords') return `${T.inst === 'AUTO' ? 'AUTO ' : ''}${T.instNow}${T.list.length ? ' · ' + T.made : ''}`;
  return `${T.inst === 'AUTO' ? 'AUTO ' : ''}${T.instNow}${T.notes.length ? ' · ' + T.notes.length + ' NOTES' : ''}${T.made ? ' · ' + T.made : ''}${T.varied ? '+VARIED' : ''}`;
}
function renderCards() {
  for (const t of TRACKS) {
    const c = document.querySelector(`.track[data-t=${t}]`), T = A.P[t];
    c.querySelector('.sub').textContent = cardSub(t);
    c.querySelector('.mute').classList.toggle('on', !!T.mute);
    c.classList.toggle('muted', !!T.mute);
    const empty = t === 'beat' ? false : t === 'chords' ? !T.list.length : !T.notes.length;
    c.classList.toggle('empty', empty);
  }
}
function buildCards() {
  const box = $('#tracks'); box.textContent = '';
  TRACKS.forEach((t, i) => {
    const c = h('section', { class: 'track', 'data-t': t, style: `--c: var(--${t})` },
      h('div', { class: 'tn' }, h('b', {}, String(i + 1)), h('i', { class: 'ring' })),
      h('div', { class: 'tb' },
        h('div', { class: 'th' }, h('span', { class: 'name' }, TNAME[t]), h('span', { class: 'sub' }), h('button', { class: 'mute', 'aria-label': 'mute ' + TNAME[t] }, 'M')),
        h('div', { class: 'tvw' }, h('canvas', { class: 'tv' })),
        h('div', { class: 'hint' }, h('span', {}, 'HOLD: LISTEN'), h('span', {}, '2× TAP: VARY'), h('span', {}, 'TAP: EDIT'))));
    box.append(c);
    pressable(c, () => openEditor(t), () => beginListen(t), () => varyNow(t));
    c.querySelector('.mute').addEventListener('click', e => { e.stopPropagation(); A.P[t].mute = !A.P[t].mute; changed(); });
  });
}
// tap = edit, hold = listen
function pressable(el, onTap, onHold, onDouble) {
  let tm = 0, x0 = 0, y0 = 0, held = false, down = false, last = 0, wait = 0;
  // a tap waits a moment: a second one makes it a double tap
  const tapped = () => { const now = performance.now(); if (onDouble && now - last < 320) { clearTimeout(wait); last = 0; onDouble(); return; } last = now; if (!onDouble) return onTap(); wait = setTimeout(() => { last = 0; onTap(); }, 300); };
  el.addEventListener('pointerdown', e => {
    if (e.target.closest('.mute') || e.button > 0) return;
    ensureAudio();
    down = true; held = false; x0 = e.clientX; y0 = e.clientY; el.classList.add('pressing');
    tm = setTimeout(() => { held = true; down = false; el.classList.remove('pressing'); vibrate(30); onHold(); }, 450);
  });
  const end = (tap) => e => { if (!down) return; down = false; clearTimeout(tm); el.classList.remove('pressing'); if (tap && !held) tapped(); };
  el.addEventListener('pointerup', end(true)); el.addEventListener('pointercancel', end(false)); el.addEventListener('pointerleave', end(false));
  el.addEventListener('pointermove', e => { if (down && Math.hypot(e.clientX - x0, e.clientY - y0) > 12) end(false)(e); });
  el.addEventListener('contextmenu', e => e.preventDefault());
}

// ---------------------------------------------------------------------------------------- vary (double tap) and undo
const undos = [];
function remember() { undos.push(JSON.stringify(serialize(A.P))); if (undos.length > 30) undos.shift(); }
function undo() { const s = undos.pop(); if (!s) return toast('NOTHING TO UNDO'); const keep = !!A.sheetBuild; A.P = revive(JSON.parse(s)); changed(); if (keep) rebuildSheet(); toast('UNDONE'); }
function varyNow(t) {
  ensureAudio(); remember();
  const amt = A.set.vary || 0.2, msg = varyTrack(A.P, t, amt);
  changed(); if (A.sheetBuild) rebuildSheet(); flashCard(t); vibrate([15, 40, 15]);
  if (!E.playing) startIfStopped();
  toast(msg + ' · ' + Math.round(amt * 100) + '%', 4500, ['UNDO', undo]);
}

// ---------------------------------------------------------------------------------------- drawing
function fitCanvas(cv) {
  const r = cv.getBoundingClientRect(), d = Math.min(2.5, window.devicePixelRatio || 1), w = Math.round(r.width * d), hh = Math.round(r.height * d);
  if (cv.width !== w || cv.height !== hh) { cv.width = w; cv.height = hh; }
  const g = cv.getContext('2d'); g.setTransform(d, 0, 0, d, 0, 0); return { g, w: r.width, h: r.height };
}
const alpha = (c, a) => { if (c.startsWith('#') && c.length === 7) return c + Math.round(a * 255).toString(16).padStart(2, '0'); return c; };
function barPat(P, s) { const bs = P.meter * P.spb, bar = Math.floor(s / bs), B = P.beat; return B.fills && bar % 4 === 3 ? B.fillPat : (bar % 2 === 1 && B.varPat) ? B.varPat : B.pattern; }
function drawCards() {
  const P = A.P, L = loopSteps(P), sn = stepNow(), pos = sn >= 0 ? sn % L : -1, font = '"VT323", ui-monospace, monospace';
  for (const t of TRACKS) {
    const cv = document.querySelector(`.track[data-t=${t}] canvas`); if (!cv) continue;
    const { g, w, h: H } = fitCanvas(cv), col = COL[t], T = P[t];
    g.clearRect(0, 0, w, H);
    // bars
    const bs = P.meter * P.spb;
    if (t === 'beat') {
      const pat = sn >= 0 ? barPat(P, sn) : P.beat.pattern, n = bs, rows = [[0], [1, 2, 3], [4, 5], [6, 7, 8, 9]], lab = ['K', 'S', 'H', 'X'];
      const cw = (w - 16) / n, rh = H / 4, j = sn >= 0 ? sn % bs : -1;
      g.font = `${Math.min(16, rh)}px ${font}`; g.textBaseline = 'middle';
      rows.forEach((rs, ri) => {
        g.fillStyle = COL.dim; g.fillText(lab[ri], 0, ri * rh + rh / 2);
        for (let i = 0; i < n; i++) {
          const v = pat ? Math.max(...rs.map(r => pat.v[r][i])) : 0, x = 16 + i * cw;
          g.fillStyle = v ? alpha(col, [0, 0.35, 0.7, 1][v]) : alpha(COL.line, i % P.spb === 0 ? 0.9 : 0.45);
          g.fillRect(x + 1, ri * rh + 2, cw - 2, rh - 4);
          if (i === j && v) { g.fillStyle = COL.fg; g.fillRect(x + 1, ri * rh + 2, cw - 2, rh - 4); }
        }
      });
      if (j >= 0) { g.strokeStyle = COL.fg; g.lineWidth = 1.5; g.strokeRect(16 + j * cw + 0.5, 0.5, cw - 1, H - 1); }
    } else if (t === 'chords') {
      const list = T.list, n = Math.max(1, list.length), sw = w / n, cur = pos >= 0 && list.length ? Math.floor(pos / (L / n)) : -1;
      if (!list.length) { emptyHint(g, w, H, col, 'HOLD TO LISTEN TO CHORDS · OR TAP → MAKE'); continue; }
      list.forEach((c, i) => {
        const x = i * sw, on = i === cur;
        g.fillStyle = on ? col : alpha(col, 0.12); g.fillRect(x + 2, 4, sw - 4, H - 8);
        g.fillStyle = on ? COL.bg : col; g.textAlign = 'center'; g.textBaseline = 'middle';
        g.font = `${Math.min(26, sw / 3.2)}px ${font}`; g.fillText(chordName(P.key, c), x + sw / 2, H * 0.42);
        g.font = `${Math.min(16, sw / 4)}px ${font}`; g.fillStyle = on ? COL.bg : COL.dim; g.fillText(chordRoman(P.key, c), x + sw / 2, H * 0.78);
        g.textAlign = 'left';
      });
    } else {
      const ns = T.notes;
      if (!ns.length) { emptyHint(g, w, H, col, t === 'bass' ? 'HOLD TO LISTEN TO THE BASS · OR TAP → MAKE' : 'HOLD TO LISTEN TO A MELODY · OR TAP → MAKE'); continue; }
      let lo = Math.min(...ns.map(n => n.m)) - 2, hi = Math.max(...ns.map(n => n.m)) + 2; if (hi - lo < 12) { const c = (hi + lo) / 2; lo = c - 6; hi = c + 6; }
      const sx = w / L, sy = (H - 6) / (hi - lo);
      for (let b = 0; b <= P.bars; b++) { g.fillStyle = alpha(COL.line, 0.9); g.fillRect(b * bs * sx, 0, 1, H); }
      for (const n of ns) {
        const on = pos >= n.s && pos < n.s + n.l;
        g.fillStyle = on ? COL.fg : alpha(col, 0.5 + 0.5 * n.v);
        g.fillRect(n.s * sx + 0.5, 3 + (hi - n.m - 0.5) * sy, Math.max(2, n.l * sx - 1.5), Math.max(3, sy));
      }
      if (pos >= 0) { g.fillStyle = COL.fg; g.fillRect(pos * sx, 0, 1.5, H); }
    }
  }
}
function emptyHint(g, w, H, col, txt) {
  g.strokeStyle = alpha(col, 0.35); g.setLineDash([4, 4]); g.strokeRect(1.5, 3.5, w - 3, H - 7); g.setLineDash([]);
  g.fillStyle = alpha(col, 0.7); g.font = `${Math.min(18, w / 26)}px "VT323", monospace`; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(txt, w / 2, H / 2); g.textAlign = 'left';
}
function frame() {
  if (!document.hidden) { drawCards(); if (A.sheetDraw) A.sheetDraw(); if (A.take && A.take.draw) A.take.draw(); }
  requestAnimationFrame(frame);
}

// ---------------------------------------------------------------------------------------- sheets (editors, settings)
function openSheet(title, color, build) {
  const s = $('#sheet'); s.style.setProperty('--c', color); s.classList.remove('hidden');
  $('#sheetTitle').textContent = title; A.sheetBuild = build; A.sheetDraw = null;
  const body = $('#sheetBody'); body.textContent = ''; build(body); body.scrollTop = 0;
}
function rebuildSheet() { if (!A.sheetBuild) return; const body = $('#sheetBody'), st = body.scrollTop; const keep = body.querySelector('.roll-scroll'), sl = keep ? keep.scrollLeft : 0; body.textContent = ''; A.sheetDraw = null; A.sheetBuild(body); body.scrollTop = st; const nr = body.querySelector('.roll-scroll'); if (nr) nr.scrollLeft = sl; }
function closeSheet() { $('#sheet').classList.add('hidden'); A.sheetBuild = null; A.sheetDraw = null; }
const sect = (label, ...kids) => h('div', { class: 'sect' }, h('div', { class: 'lbl' }, label), ...kids);
function chips(opts, cur, pick, labelOf) {
  return h('div', { class: 'chips' }, opts.map(o => h('button', { class: 'chip' + (o === cur ? ' on' : ''), onclick: () => { pick(o); } }, labelOf ? labelOf(o) : String(o))));
}
function btn(label, fn, cls = '') { return h('button', { class: 'btn ' + cls, onclick: fn }, label); }
function slider(val, min, max, step, fn) { const i = h('input', { type: 'range', min, max, step, value: val }); i.addEventListener('input', () => fn(+i.value)); return i; }
const redo = () => { changed(); rebuildSheet(); };

function openEditor(t) {
  const col = `var(--${t})`;
  if (t === 'beat') openSheet('1 · BEAT', col, editBeat);
  else if (t === 'bass') openSheet('2 · BASS', col, b => editNotes(b, 'bass'));
  else if (t === 'chords') openSheet('3 · CHORDS', col, editChords);
  else openSheet('4 · MELODY', col, b => editNotes(b, 'melody'));
}
// ---- beat
function editBeat(body) {
  const P = A.P, B = P.beat;
  A.ed = A.ed || {}; const which = A.ed.beatBar || 'pattern';
  body.append(
    h('p', { class: 'note' }, 'HOLD THE CARD TO LISTEN: MUSIC AROUND YOU, OR DRUM WITH YOUR FINGERS ON THE TABLE OR ON THE PADS. THE BEAT IS SPREAD OVER THE BAR ON ITS OWN.'),
    sect('DRUMS FROM', chips(['HEARD', 'MIX', 'STYLE'], B.heard ? B.src : 'STYLE', o => { if (!B.heard && o !== 'STYLE') return toast('LISTEN FIRST (HOLD THE BEAT CARD)'); B.src = o; buildBeat(P); redo(); }, o => o === 'MIX' ? 'HEARD + STYLE' : o)),
    sect('STYLE', chips(['AUTO', ...STYLES.map(s => s.name)], B.styleAuto ? 'AUTO' : STYLES[B.style].name, o => {
      if (o === 'AUTO') { B.styleAuto = true; if (B.feel) B.style = autoStyle(B.feel); }
      else { B.styleAuto = false; B.style = ST[o]; const S = STYLES[B.style]; setGrid(P, S.spb, S.beats); if (!B.heard) retime(P, clamp(P.bpm, S.lo, S.hi)); }
      buildBeat(P); redo();
    }, o => o === 'AUTO' ? `AUTO${B.styleAuto ? ' (' + STYLES[B.style].name + ')' : ''}` : o)),
    sect('KIT', chips(['AUTO', ...KITS], B.kitAuto ? 'AUTO' : KITS[B.kit], o => { if (o === 'AUTO') B.kitAuto = true; else { B.kitAuto = false; B.kit = KITS.indexOf(o); } redo(); })),
  );
  // the grid: one bar; tap a step: off -> hit -> loud -> soft -> off
  const pat = B[which], n = P.spb * P.meter, grid = h('div', { class: 'dgrid', style: `--n:${n}` });
  DRUMS.forEach((d, r) => {
    grid.append(h('button', { class: 'dl', onclick: () => playDrum(gr(), B.kit, r, E.ctx.currentTime, 2) }, d));
    for (let i = 0; i < n; i++) {
      const v = pat.v[r][i], c = h('button', { class: `dc v${v}${i % P.spb === 0 ? ' beat' : ''}`, 'data-i': i });
      c.addEventListener('click', () => { const nv = [2, 0, 1, 3][v]; pat.v[r][i] = nv; if (nv) playDrum(gr(), B.kit, r, E.ctx.currentTime, nv); changed(); rebuildSheet(); });
      grid.append(c);
    }
  });
  body.append(sect('PATTERN', chips(['pattern', 'varPat', 'fillPat'], which, o => { A.ed.beatBar = o; rebuildSheet(); }, o => ({ pattern: 'MAIN BAR', varPat: 'VARIATION', fillPat: 'FILL' })[o]), grid,
    h('div', { class: 'row' }, btn('VARY ' + Math.round((A.set.vary || 0.2) * 100) + '%', () => varyNow('beat'), 'go'), btn('CLEAR BAR', () => { B[which] = emptyPattern(P.spb, P.meter); redo(); }), btn('BACK TO STYLE', () => { B.src = 'STYLE'; buildBeat(P); redo(); }), btn(B.fills ? 'FILLS: ON' : 'FILLS: OFF', () => { B.fills = !B.fills; redo(); }, B.fills ? 'on' : ''))));
  const sw = sect('SWING ' + Math.round(P.swing * 100) + '%', slider(P.swing, 0, 0.8, 0.05, v => { P.swing = v; changed(); sw.firstChild.textContent = 'SWING ' + Math.round(v * 100) + '%'; }));
  body.append(sw);
  volMute(body, 'beat');
  A.sheetDraw = () => { const sn = stepNow(); const j = sn >= 0 ? sn % n : -1; if (j === A.ed.lastJ) return; A.ed.lastJ = j; grid.querySelectorAll('.dc.now').forEach(e => e.classList.remove('now')); if (j >= 0) grid.querySelectorAll(`.dc[data-i="${j}"]`).forEach(e => e.classList.add('now')); };
}
function volMute(body, t) {
  const T = A.P[t];
  body.append(sect('VOLUME', h('div', { class: 'row' }, slider(T.vol ?? 1, 0, 1.5, 0.05, v => { T.vol = v; if (E.G) E.G.bus[t].gain.value = v; autosave(); }), btn(T.mute ? 'MUTED' : 'MUTE', () => { T.mute = !T.mute; redo(); }, T.mute ? 'on' : ''))));
}
// ---- bass and melody: sound, a piano roll in the scale, make, clear
function editNotes(body, part) {
  const P = A.P, T = P[part], isB = part === 'bass', L = loopSteps(P);
  A.ed = A.ed || {}; const len = A.ed[part + 'Len'] || (isB ? 2 : 2);
  body.append(h('p', { class: 'note' }, isB ? 'HOLD THE CARD TO LISTEN TO A BASS LINE (PLAYED, HUMMED LOW, OR A SONG NEARBY). NOTES GO ON THE BEAT, IN THE KEY, ON THE CHORD.' : 'HOLD THE CARD AND SING, HUM, WHISTLE OR PLAY. NOTES GO ON THE RHYTHM, IN THE SCALE, AND ON THE CHORD ON THE STRONG BEATS.'));
  const list = isB ? BASS_SOUNDS : MEL_INST, cur = isB ? T.sound : T.inst;
  body.append(sect(isB ? 'SOUND' : 'INSTRUMENT', chips(['AUTO', ...list], cur, o => { if (isB) T.sound = o; else T.inst = o; update(P); preview(part); redo(); }, o => o === 'AUTO' ? `AUTO (${isB ? T.soundNow : T.instNow})` : o)));
  // the roll: rows are the notes of the scale (2 octaves), columns the steps of the loop
  const key = P.key, sc = scalePcs(key), root = isB ? 28 : 55, top = isB ? 55 : 86;
  const rows = []; for (let m = top; m >= root; m--) if (sc.includes(mod12(m))) rows.push(m);
  T.notes.forEach(n => { if (!rows.includes(n.m)) { rows.push(n.m); rows.sort((a, b) => b - a); } });
  const RH = 22, CW = 22, lab = h('canvas', { class: 'roll-lab', style: `height:${rows.length * RH}px` }), cv = h('canvas', { class: 'roll', style: `width:${L * CW}px;height:${rows.length * RH}px` });
  const scroll = h('div', { class: 'roll-scroll' }, cv);
  const draw = () => {
    const { g, w, h: H } = fitCanvas(cv), col = COL[part], bs = P.meter * P.spb, sn = stepNow(), pos = sn >= 0 ? sn % L : -1;
    g.clearRect(0, 0, w, H);
    for (let s = 0; s < L; s++) {
      const ch = P.chords.list.length ? chordPcs(key, chordAt(P, s)) : [];
      rows.forEach((m, r) => {
        const inCh = ch.includes(mod12(m)), isRoot = mod12(m) === key.root;
        g.fillStyle = inCh ? alpha(COL.chords, 0.13) : isRoot ? alpha(COL.line, 0.8) : alpha(COL.line, 0.35);
        g.fillRect(s * CW + 1, r * RH + 1, CW - 2, RH - 2);
      });
      if (s % bs === 0) { g.fillStyle = COL.dim; g.fillRect(s * CW, 0, 1.5, H); } else if (s % P.spb === 0) { g.fillStyle = alpha(COL.dim, 0.5); g.fillRect(s * CW, 0, 1, H); }
    }
    for (const n of T.notes) { const r = rows.indexOf(n.m); if (r < 0) continue; const on = pos >= n.s && pos < n.s + n.l; g.fillStyle = on ? COL.fg : alpha(col, 0.55 + 0.45 * n.v); g.fillRect(n.s * CW + 1, r * RH + 2, n.l * CW - 2, RH - 4); }
    if (pos >= 0) { g.fillStyle = COL.fg; g.fillRect(pos * CW, 0, 2, H); }
    const lb = fitCanvas(lab); lb.g.clearRect(0, 0, lb.w, lb.h); lb.g.font = '16px "VT323", monospace'; lb.g.textBaseline = 'middle';
    rows.forEach((m, r) => { lb.g.fillStyle = mod12(m) === key.root ? COL[part] : COL.dim; lb.g.fillText(midiName(m, key), 4, r * RH + RH / 2); });
  };
  let px = 0, py = 0;
  cv.addEventListener('pointerdown', e => { px = e.clientX; py = e.clientY; });
  cv.addEventListener('click', e => {
    if (Math.hypot(e.clientX - px, e.clientY - py) > 8) return;
    const r = cv.getBoundingClientRect(), s = Math.floor((e.clientX - r.left) / CW), m = rows[Math.floor((e.clientY - r.top) / RH)];
    if (s < 0 || s >= L || m === undefined) return;
    const hit = T.notes.findIndex(n => n.m === m && s >= n.s && s < n.s + n.l);
    if (hit >= 0) T.notes.splice(hit, 1);
    else {
      const l = Math.min(len, L - s);
      T.notes = T.notes.filter(n => !(n.s < s + l && s < n.s + n.l) || (n.s < s && (n.l = s - n.s) > 0));
      T.notes.push({ s, l, m, v: 1 }); T.notes.sort((a, b) => a.s - b.s);
      playNote(ensureAudio(), gr().bus[part], isB ? T.soundNow : T.instNow, m + (T.oct || 0) * 12, E.ctx.currentTime + 0.01, 0.3, 0.9);
    }
    T.made = T.made || 'EDITED'; changed(); draw();
  });
  body.append(sect('NOTES  (TAP A STEP TO ADD, TAP A NOTE TO REMOVE · SHADED = IN THE CHORD)', h('div', { class: 'roll-wrap' }, lab, scroll),
    h('div', { class: 'row' }, h('span', { class: 'mini' }, 'NEW NOTE'), chips([1, 2, P.spb, P.spb * 2], len, o => { A.ed[part + 'Len'] = o; rebuildSheet(); }, o => o === 1 ? '1 STEP' : o === 2 ? '2 STEPS' : o === P.spb ? '1 BEAT' : '2 BEATS'))));
  A.sheetDraw = draw;
  body.append(sect('MAKE', h('div', { class: 'row' },
    btn(isB ? 'BASS FROM THE CHORDS' : 'MELODY FROM THE CHORDS', () => {
      if (!P.chords.list.length) { P.chords.list = genProgression(P.key, P.beat.style, P.bars, P.chords.per); P.chords.made = 'THEORY'; update(P); }
      rngS = (Date.now() & 0xffffff) + 1; T.notes = isB ? genBass(P) : genMelody(P); T.made = 'THEORY'; T.varied = 0; startIfStopped(); redo();
    }, 'go'),
    btn('VARY ' + Math.round((A.set.vary || 0.2) * 100) + '%', () => varyNow(part)),
    btn('ON THE CHORDS NOW', () => { snapToChords(P, part); toast('STRONG BEATS MOVED ONTO CHORD NOTES'); redo(); }),
    btn('CLEAR', () => { T.notes = []; T.made = ''; T.varied = 0; redo(); }))),
    sect('OCTAVE', h('div', { class: 'row' }, chips([-2, -1, 0, 1, 2], T.oct || 0, o => { T.oct = o; redo(); }, o => (o > 0 ? '+' : '') + o))),
    sect('WHEN LISTENING', h('div', { class: 'row' }, btn(T.snapChord ? 'SNAP TO CHORD: ON' : 'SNAP TO CHORD: OFF', () => { T.snapChord = !T.snapChord; redo(); }, T.snapChord ? 'on' : ''))));
  volMute(body, part);
  requestAnimationFrame(() => { draw(); const first = T.notes[0]; if (first) scroll.scrollLeft = Math.max(0, first.s * CW - 40); });
}
function snapToChords(P, part) {
  if (!P.chords.list.length) return;
  P[part].notes.forEach(n => { if (n.s % P.spb === 0 || n.l >= P.spb) { const c = nearestPc(n.m, chordPcs(P.key, chordAt(P, n.s))); if (Math.abs(c - n.m) <= 2) n.m = c; } });
}
function preview(part) {
  const P = A.P, ctx = ensureAudio(), t = ctx.currentTime + 0.02;
  if (part === 'chords') { const v = voiceChords(P.key, [P.chords.list[0] || { d: 0, q: null }], false)[0]; v.forEach(m => playNote(ctx, E.G.bus.chords, P.chords.instNow, m, t, 0.8, 0.7)); return; }
  const T = P[part], base = part === 'bass' ? 36 + P.key.root : 60 + P.key.root;
  [0, 4, 7].forEach((d, i) => playNote(ctx, E.G.bus[part], part === 'bass' ? T.soundNow : T.instNow, snapScale(base + d, P.key) + (T.oct || 0) * 12, t + i * 0.16, 0.15, 0.85));
}
function startIfStopped() { if (!E.playing) { startLoop(() => A.P); renderTop(); } }
// ---- chords
function editChords(body) {
  const P = A.P, C = P.chords, key = P.key;
  A.ed = A.ed || {}; let sel = A.ed.chSel ?? 0; if (sel >= C.list.length) sel = 0;
  body.append(h('p', { class: 'note' }, `HOLD THE CARD TO LISTEN TO CHORDS (GUITAR, PIANO, A SONG). THEY ARE READ IN THE KEY (${keyName(key)}${P.keyAuto ? ', AUTO' : ', SET BY YOU'}) AND CHOSEN SO THEY FOLLOW EACH OTHER THE WAY HARMONY DOES, ONE PER BAR OR HALF BAR, ON THE BEAT.`));
  if (C.list.length) {
    const slots = h('div', { class: 'slots', style: `--per:${C.per}` });
    C.list.forEach((c, i) => slots.append(h('button', { class: 'slot' + (i === sel ? ' on' : ''), onclick: () => { A.ed.chSel = i; rebuildSheet(); } }, h('b', {}, chordName(key, c)), h('small', {}, chordRoman(key, c)))));
    // what can come next: the chords of the key, the likeliest after the one before marked
    const prev = C.list[(sel - 1 + C.list.length) % C.list.length], tr = TRANS[key.mode][prev.d], best = [0, 1, 2, 3, 4, 5, 6].sort((a, b) => tr[b] - tr[a]).slice(0, 3);
    const pick = h('div', { class: 'chips big' }, [0, 1, 2, 3, 4, 5, 6].map(d => {
      const c = { d, q: null }, on = C.list[sel].d === d;
      return h('button', { class: 'chip' + (on ? ' on' : '') + (best.includes(d) ? ' good' : ''), onclick: () => { C.list[sel] = { d, q: null }; C.made = C.made === 'HEARD' ? 'HEARD+EDIT' : C.made || 'EDITED'; changed(); preview1(c); A.ed.chSel = Math.min(C.list.length - 1, sel + 1); rebuildSheet(); } }, h('b', {}, chordName(key, c)), h('small', {}, chordRoman(key, c) + (best.includes(d) ? ' ★' : '')));
    }));
    const quals = chips(['KEY', '7', 'maj7', 'm7', 'sus2', 'sus4'], C.list[sel].q || 'KEY', o => { C.list[sel] = { d: C.list[sel].d, q: o === 'KEY' ? null : o }; changed(); preview1(C.list[sel]); rebuildSheet(); });
    body.append(sect('THE LOOP (TAP ONE TO CHANGE IT)', slots), sect(`CHORD ${sel + 1}: PICK  (★ = FOLLOWS ${chordName(key, prev)} WELL)`, pick), sect('COLOUR', quals));
    A.sheetDraw = () => { const sn = stepNow(); const k = sn >= 0 ? Math.floor((sn % loopSteps(P)) / (loopSteps(P) / C.list.length)) : -1; if (k === A.ed.lastK) return; A.ed.lastK = k; slots.querySelectorAll('.slot').forEach((e, i) => e.classList.toggle('now', i === k)); };
  } else body.append(h('p', { class: 'note warn' }, 'NO CHORDS YET. HOLD THE CARD TO LISTEN, OR MAKE SOME BELOW.'));
  body.append(sect('MAKE', h('div', { class: 'row' },
    btn('FROM MUSIC THEORY', () => { rngS = (Date.now() & 0xffffff) + 1; C.list = genProgression(key, P.beat.style, P.bars, C.per); C.made = 'THEORY'; startIfStopped(); redo(); }, 'go'),
    btn('VARY ' + Math.round((A.set.vary || 0.2) * 100) + '%', () => varyNow('chords')),
    btn('FIT TO THE MELODY + BASS', () => { if (!P.melody.notes.length && !P.bass.notes.length) return toast('NO MELODY OR BASS YET'); C.list = harmonize(P); C.made = 'FIT'; redo(); }),
    btn('CLEAR', () => { C.list = []; C.made = ''; redo(); }))),
    sect('PROGRESSIONS', chips(PROG_NAMES[key.mode], null, o => { const p = PROGS[key.mode][PROG_NAMES[key.mode].indexOf(o)], n = P.bars * C.per; C.list = Array.from({ length: n }, (_, i) => ({ d: n === 1 ? p[0] : n === 2 ? p[i * 2] : p[Math.floor(i * 4 / n) % 4], q: null })); C.made = 'THEORY'; startIfStopped(); redo(); })),
    sect('CHORDS PER BAR', chips([1, 2], C.per, o => { setPer(P, o); redo(); })),
    sect('RHYTHM', chips(CHORD_RHY_NAMES, C.rhythm, o => { C.rhythm = o; redo(); }, o => o === 'AUTO' ? `AUTO (${STYLE_CHORDS[STYLES[P.beat.style].chordRhythm][0]})` : o)),
    sect('INSTRUMENT', chips(['AUTO', ...CHORD_INST], C.inst, o => { C.inst = o; update(P); preview('chords'); redo(); }, o => o === 'AUTO' ? `AUTO (${C.instNow})` : o)));
  volMute(body, 'chords');
}
function preview1(c) { const P = A.P, ctx = ensureAudio(); voiceChords(P.key, [c], false)[0].forEach(m => playNote(ctx, E.G.bus.chords, P.chords.instNow, m, ctx.currentTime + 0.02, 0.7, 0.7)); }

// ---- settings
function openSettings() { openSheet('SETTINGS', 'var(--fg)', editSettings); }
function editSettings(body) {
  const P = A.P, S = A.set;
  body.append(sect('KEY', h('div', { class: 'row' }, btn(P.keyAuto ? 'AUTO KEY: ON' : 'AUTO KEY: OFF', () => { P.keyAuto = !P.keyAuto; redo(); }, P.keyAuto ? 'on' : '')),
    chips([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11], P.key.root, o => { P.keyAuto = false; moveToKey(P, { root: o, mode: P.key.mode }); redo(); }, o => pcName(o, { root: o, mode: P.key.mode })),
    chips(['maj', 'min'], P.key.mode, o => { P.keyAuto = false; moveToKey(P, { root: P.key.root, mode: o }); redo(); }, o => o === 'maj' ? 'MAJOR' : 'MINOR'),
    h('p', { class: 'mini' }, 'AUTO: THE KEY COMES FROM WHAT IT HEARS. PICKING A KEY TURNS AUTO OFF AND MOVES EVERY PART INTO IT.')));
  body.append(sect('TEMPO', h('div', { class: 'row' }, btn('−1', () => { retime(P, Math.max(40, Math.round(P.bpm) - 1)); redo(); }), h('b', { class: 'val' }, P.bpm.toFixed(1)), btn('+1', () => { retime(P, Math.min(240, Math.round(P.bpm) + 1)); redo(); }),
    btn('½×', () => { retime(P, Math.max(40, P.bpm / 2)); redo(); }), btn('2×', () => { retime(P, Math.min(240, P.bpm * 2)); redo(); }), btn("TAP", () => tapTempoBtn()))));
  body.append(sect('BAR', chips(['AUTO', '3', '4'], S.meter, o => { S.meter = o; saveSet(); if (o !== 'AUTO') setGrid(P, P.spb, +o); redo(); }, o => o === 'AUTO' ? 'AUTO 3/4 OR 4/4' : o + '/4'),
    chips([4, 3], P.spb, o => { setGrid(P, o, P.meter); buildBeat(P); redo(); }, o => o === 4 ? '16THS' : 'TRIPLETS'),
    chips([1, 2, 4, 8], P.bars, o => { setBars(P, o); redo(); }, o => o + (o === 1 ? ' BAR' : ' BARS'))));
  body.append(sect('DOUBLE TAP A TRACK: VARY IT BY', chips([0.1, 0.2, 0.35, 0.5], A.set.vary || 0.2, o => { A.set.vary = o; saveSet(); rebuildSheet(); }, o => Math.round(o * 100) + '%'),
    h('p', { class: 'mini' }, 'IN TIME, IN THE KEY, ON THE CHORDS. THE MESSAGE THAT COMES UP HAS UNDO.')));
  body.append(sect('WHILE LISTENING, PLAY', chips(['CLICK', 'ALL', 'NONE'], S.guide, o => { S.guide = o; saveSet(); rebuildSheet(); }, o => ({ CLICK: 'A CLICK', ALL: 'EVERYTHING (HEADPHONES)', NONE: 'NOTHING' })[o]),
    h('p', { class: 'mini' }, 'THE CLICK KEEPS YOU IN TIME AND IS EASY FOR THE APP TO TELL APART FROM YOUR NOTES. WITH HEADPHONES YOU CAN HEAR EVERYTHING.')));
  body.append(sect('SOUND DELAY (SPEAKER → MIC)', h('div', { class: 'row' },
    h('b', { class: 'val' }, Math.round(roundTrip() * 1000) + ' MS' + (S.latTested ? '' : ' (GUESS)')),
    btn('−10', () => { S.lat = roundTrip() - 0.01; S.latTested = true; saveSet(); rebuildSheet(); }), btn('+10', () => { S.lat = roundTrip() + 0.01; S.latTested = true; saveSet(); rebuildSheet(); }),
    btn('TEST', async () => { toast('LISTENING TO 8 CLICKS…', 4000); try { S.lat = await latencyTest(); S.latTested = true; saveSet(); toast('DELAY ' + Math.round(S.lat * 1000) + ' MS'); } catch (e) { toast(e.name === 'NotAllowedError' || e.name === 'SecurityError' ? 'THE MIC IS OFF IN THIS VIEW' : e.message, 3500); } rebuildSheet(); }, 'go'),
    btn('GUESS', () => { S.latTested = false; saveSet(); rebuildSheet(); }))));
  const songs = store.get('songs', {});
  const nameIn = h('input', { class: 'name', value: P.name, maxlength: 24 }); nameIn.addEventListener('change', () => { P.name = nameIn.value.toUpperCase().slice(0, 24) || 'SONG'; changed(); });
  body.append(sect('SONG', nameIn, h('div', { class: 'row' },
    btn('SAVE', () => { const s = store.get('songs', {}); s[P.name] = serialize(P); toast(store.set('songs', s) ? 'SAVED ' + P.name : 'COULD NOT SAVE HERE'); rebuildSheet(); }, 'go'),
    btn('NEW', () => { loadProject(newProject()); }), btn('DEMO', () => { loadProject(demoProject()); startIfStopped(); })),
    h('div', { class: 'songs' }, Object.keys(songs).sort().map(k => h('div', { class: 'song' }, h('span', {}, k), btn('LOAD', () => { loadProject(revive(songs[k])); toast('LOADED ' + k); }), btn('✕', () => { const s = store.get('songs', {}); delete s[k]; store.set('songs', s); rebuildSheet(); }))))));
  body.append(sect('EXPORT', h('div', { class: 'row' }, btn('AUDIO + MIDI (.ZIP)', exportZip, 'go'), btn('SONG FILE (.JSON)', () => saveFile(fileBase() + '.json', new Blob([JSON.stringify(serialize(P))], { type: 'application/json' }))), btn('OPEN SONG FILE', () => $('#jsonIn').click()))));
  body.append(sect('LOOK', chips(['auto', 'dark', 'light'], S.theme, o => { S.theme = o; saveSet(); applyTheme(); rebuildSheet(); }, o => o.toUpperCase())));
  body.append(h('p', { class: 'mini' }, 'BEAT-CUBE WEB · LISTENING NEEDS THE MICROPHONE: OPEN THIS PAGE ON ITS OWN IN THE PHONE\'S BROWSER (FOR EXAMPLE ON ERROR.BLUE). INSIDE THE CLAUDE APP, PLAY THE PADS AND KEYS INSTEAD, OR RECORD WITH THE PHONE.'));
}
function saveSet() { store.set('settings', A.set); }
const taps = []; function tapTempoBtn() { const t = performance.now(); if (taps.length && t - taps[taps.length - 1] > 2000) taps.length = 0; taps.push(t); if (taps.length >= 3) { const g = median(diffs(taps)); let b = 60000 / g; while (b < 60) b *= 2; while (b > 200) b /= 2; retime(A.P, Math.round(b * 10) / 10); changed(); rebuildSheet(); } else toast('TAP ' + (3 - taps.length) + ' MORE'); }
function loadProject(P) { A.P = P; for (const t of TRACKS) if (E.G) E.G.bus[t].gain.value = P[t].vol ?? 1; closeSheet(); changed(); }
function applyTheme() { const t = A.set.theme === 'auto' ? (matchMedia('(prefers-color-scheme: light)').matches ? 'light' : 'dark') : A.set.theme; document.documentElement.dataset.theme = t; readColors(); }

// ---------------------------------------------------------------------------------------- export
const fileBase = () => 'beatcube-' + (A.P.name || 'song').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '');
async function saveFile(name, blob) {
  if (A.dl) {
    try { await A.dl.save({ filename: name, data: blob }); toast('SAVED ' + name); return; }
    catch (e) { if (e && e.code === 'declined') return toast('NOT SAVED'); if (e && e.code === 'host_unavailable') return toast('OPEN IN A BROWSER TO SAVE FILES', 4000); if (e && e.code === 'rate_limited') return toast('ONE MOMENT — TRY AGAIN'); }
  }
  const a = h('a', { href: URL.createObjectURL(blob), download: name }); document.body.append(a); a.click(); setTimeout(() => { URL.revokeObjectURL(a.href); a.remove(); }, 5000);
}
async function exportZip() {
  const P = A.P, loopDur = 60 / P.bpm * P.meter * P.bars, loops = clamp(Math.ceil(24 / loopDur), 2, 16);
  toast('MAKING THE AUDIO…', 20000);
  try {
    const wav = await renderWav(P, loops), mid = makeMidi(P, loops), js = new TextEncoder().encode(JSON.stringify(serialize(P), null, 1)), b = fileBase();
    await saveFile(b + '.zip', makeZip([[b + '.wav', wav], [b + '.mid', mid], [b + '.json', js]]));
  } catch (e) { toast('EXPORT FAILED: ' + e.message, 4000); }
}

// ---------------------------------------------------------------------------------------- listening
async function beginListen(t) {
  if (A.take) return;
  closeSheet(); const ctx = ensureAudio(), P = A.P;
  const tk = A.take = { track: t, kind: 'mic', pads: [], chunks: [], n: 0, sr: ctx.sampleRate, recT0: null, start: ctx.currentTime, wasPlaying: E.playing, loop: false, live: {} };
  // the beat: silence (the room is listened to). The other parts: the loop keeps time; what is heard depends on the setting
  if (t === 'beat') { if (E.playing) stopLoop(); }
  else { if (!E.playing) startLoop(() => A.P); tk.loop = true; }
  setGate(tk, false);
  showListen(tk);
  A.micState = 'ASKING FOR THE MICROPHONE…'; micLine();
  try {
    const stream = await openMic();
    if (A.take !== tk) { stream.getTracks().forEach(x => x.stop()); return; }
    capture(stream, tk); A.micState = 'MIC ON · LISTENING'; tk.mic = true; setGate(tk, true);
  } catch (e) {
    tk.mic = false; A.micState = e.name === 'NotAllowedError' || e.name === 'SecurityError' ? 'THE MIC IS OFF IN THIS VIEW · USE THE PADS, OR RECORD WITH THE PHONE' : e.name === 'NotFoundError' ? 'NO MICROPHONE FOUND · USE THE PADS' : 'NO MIC HERE (' + (e.name || e.message) + ') · USE THE PADS';
  }
  micLine(); renderTop();
  tk.timer = setInterval(() => liveTick(tk), 100);
  tk.auto = setTimeout(() => { if (A.take === tk) finishListen(); }, 60000);
}
function setGate(tk, mic) {
  if (tk.track === 'beat') { E.gate = {}; return; }
  const g = A.set.guide, off = { beat: false, bass: false, chords: false, melody: false };
  if (!mic || g === 'ALL') E.gate = { [tk.track]: false };       // pads: no mic to confuse, hear it all
  else if (g === 'CLICK') E.gate = { ...off, click: true };
  else E.gate = off;
}
function micLine() { const m = $('#lMic'); if (m) { m.textContent = A.micState; m.classList.toggle('warn', /OFF|NO MIC/.test(A.micState)); } }
function endTake(tk) { clearInterval(tk.timer); clearTimeout(tk.auto); if (tk.release) tk.release(); tk.release = null; }
function cancelListen() {
  const tk = A.take; if (!tk) return; endTake(tk); A.take = null; E.gate = {}; hideListen();
  if (tk.track === 'beat' && tk.wasPlaying) startLoop(() => A.P); else if (tk.track !== 'beat' && !tk.wasPlaying) stopLoop();
  renderTop();
}
async function finishListen() {
  const tk = A.take; if (!tk || tk.busy) return; tk.busy = true;
  endTake(tk); tk.end = E.ctx ? heardTime() : 0;
  if (tk.n > tk.sr * 0.6) tk.x = joinChunks(tk.chunks, tk.n);
  $('#lBig').textContent = 'WORKING…'; $('#lSmall').textContent = 'FINDING THE ' + ({ beat: 'BEAT', bass: 'BASS NOTES', chords: 'CHORDS', melody: 'NOTES' })[tk.track];
  await new Promise(r => setTimeout(r, 40));
  let res; A.lastTake = tk;
  try { res = useTake(A.P, tk); } catch (e) { console.error(e); res = { err: 'SOMETHING WENT WRONG: ' + e.message }; }
  A.take = null; E.gate = {}; hideListen();
  if (res.err) { toast(res.err, 4500); if (tk.track === 'beat' && tk.wasPlaying) startLoop(() => A.P); renderTop(); return; }
  if (tk.track === 'beat') { stopLoop(); startLoop(() => A.P, res.t0); } else if (!E.playing) startLoop(() => A.P);
  changed(); toast(res.msg, 4000); flashCard(tk.track);
}
function useTake(P, tk) { return tk.track === 'beat' ? useBeat(P, tk) : tk.track === 'chords' ? useChords(P, tk) : usePitched(P, tk.track, tk); }
function flashCard(t) { const c = document.querySelector(`.track[data-t=${t}]`); c.classList.remove('flash'); void c.offsetWidth; c.classList.add('flash'); }
// a recording made by the phone's own recorder, or a song file
async function fileTake(file) {
  const t = A.take ? A.take.track : A.fileFor; if (!t || !file) return;
  if (A.take) { endTake(A.take); A.take = null; E.gate = {}; hideListen(); }
  toast('READING ' + file.name.toUpperCase().slice(0, 30) + '…', 20000);
  try {
    const { x, sr } = await fileAudio(file);
    const res = useTake(A.P, { track: t, kind: 'file', x, sr, pads: [], loop: false });
    if (res.err) return toast(res.err, 4500);
    if (t === 'beat') stopLoop();
    if (!E.playing) startLoop(() => A.P);
    changed(); toast(res.msg, 4000); flashCard(t);
  } catch (e) { toast('COULD NOT READ THAT FILE (' + e.message + ')', 4500); }
}

// the listening screen: what it hears, live; and pads to play instead
function showListen(tk) {
  const t = tk.track, P = A.P, L = $('#listen');
  L.style.setProperty('--c', `var(--${t})`); L.classList.remove('hidden');
  $('#lTitle').textContent = 'LISTENING · ' + TNAME[t];
  $('#lBig').textContent = '…';
  $('#lSmall').textContent = { beat: 'MUSIC AROUND YOU, OR DRUM ON THE TABLE OR THE PADS', bass: 'A BASS LINE: PLAY IT, HUM IT LOW, OR A SONG NEARBY', chords: 'PLAY CHORDS, OR A SONG NEARBY · OR TAP THE CHORDS ON THE BEAT', melody: 'SING, HUM, WHISTLE OR PLAY · OR USE THE KEYS' }[t];
  const pads = $('#lPads'); pads.textContent = ''; pads.className = 'pads ' + t;
  const hold = (el, down, up) => { el.addEventListener('pointerdown', e => { e.preventDefault(); try { el.setPointerCapture(e.pointerId); } catch (x) {} el.classList.add('hit'); down(e); }); const u = e => { if (!el.classList.contains('hit')) return; el.classList.remove('hit'); up && up(e); }; el.addEventListener('pointerup', u); el.addEventListener('pointercancel', u); };
  if (t === 'beat') {
    [[0, 'KICK'], [1, 'SNARE'], [4, 'HAT'], [3, 'CLAP']].forEach(([r, nm]) => { const b = h('button', { class: 'pad' }, nm); hold(b, e => { playDrum(E.G, P.beat.kit, r, E.ctx.currentTime, 2); tk.pads.push({ t: heardTime(e), pad: r, vel: 2 }); tk.live.taps = (tk.live.taps || 0) + 1; }); pads.append(b); });
  } else if (t === 'chords') {
    for (let d = 0; d < 7; d++) { const c = { d, q: null }, b = h('button', { class: 'pad' }, h('b', {}, chordName(P.key, c)), h('small', {}, chordRoman(P.key, c))); hold(b, e => { preview1(c); tk.pads.push({ t: heardTime(e), d }); $('#lBig').textContent = chordName(P.key, c); }); pads.append(b); }
  } else {
    const isB = t === 'bass', sc = SCALE[P.key.mode]; let base = (isB ? 36 : 60) + P.key.root; if (base > (isB ? 43 : 66)) base -= 12;
    for (let i = 0; i < 10; i++) {
      const m = base + Math.floor(i / 7) * 12 + sc[i % 7], b = h('button', { class: 'pad key' + (i % 7 === 0 ? ' root' : ''), 'data-m': m }, midiName(m, P.key));
      let ev = null;
      hold(b, e => { playNote(E.ctx, E.G.bus[t], isB ? P.bass.soundNow : P.melody.instNow, m + (P[t].oct || 0) * 12, E.ctx.currentTime, 0.3, 0.9); ev = { t0: heardTime(e), m }; $('#lBig').textContent = midiName(m, P.key); }, e => { if (ev) { ev.t1 = Math.max(ev.t0 + 0.05, heardTime(e)); tk.pads.push(ev); ev = null; } });
      pads.append(b);
    }
  }
  tk.draw = () => drawLive(tk);
  $('#lLevel').style.setProperty('--lv', 0);
}
// the beats of the bar, the one playing now lit (the loop keeps time while listening)
function beatDots(g, w, col) {
  const P = A.P, sn = stepNow(); if (sn < 0) return; const bs = P.meter * P.spb, b = Math.floor((sn % bs) / P.spb), bar = Math.floor((sn % loopSteps(P)) / bs);
  for (let i = 0; i < P.meter; i++) { g.fillStyle = i === b ? col : alpha(COL.line, 1); g.fillRect(w - (P.meter - i) * 18, 0, 12, 8); }
  g.fillStyle = COL.dim; g.font = '14px "VT323", monospace'; g.textBaseline = 'top'; g.fillText('BAR ' + (bar + 1) + '/' + P.bars, 0, 0);
}
function hideListen() { $('#listen').classList.add('hidden'); }
// every 100 ms: the level, and what it hears so far
function liveTick(tk) {
  const lv = $('#lLevel'), db = tk.peakHold ? 20 * Math.log10(tk.peakHold + 1e-9) : -90;
  lv.style.setProperty('--lv', clamp((db + 60) / 60, 0, 1).toFixed(3));
  const L = tk.live, sec = tk.n / (tk.sr || 48000), now = performance.now();
  $('#lTime').textContent = (tk.mic ? sec : (E.ctx.currentTime - tk.start)).toFixed(1) + ' S';
  if (tk.track === 'beat') {
    if (tk.pads.length >= 2) { const g = diffs(tk.pads.map(e => e.t)).filter(d => d > 0.1); if (g.length) { let b = 60 / median(g); while (b < 70) b *= 2; while (b > 180) b /= 2; $('#lBig').textContent = '~' + Math.round(b) + ' BPM'; } $('#lSmall').textContent = tk.pads.length + ' TAPS · STOP WHEN YOU HAVE PLAYED 2 BARS OR MORE'; }
    else if (tk.mic && sec > 3 && (!L.at || now - L.at > 1500)) {
      L.at = now; const r = analyzeBeat(decimate(lastSeconds(tk, 10), 2, 0, tk.sr), tk.sr / 2);
      if (r.ok) { L.r = r; $('#lBig').textContent = r.bpm.toFixed(1) + ' BPM'; $('#lSmall').textContent = `${STYLES[autoStyle(r)].name} · ${r.meter}/4${r.pattern.tapping ? ' · FINGER DRUMS' : ''}${r.conf < 0.3 ? ' · NOT SURE YET' : ''}`; }
    }
  } else if (tk.track === 'chords') {
    if (tk.mic && sec > 1.2 && (!L.at || now - L.at > 400)) {
      L.at = now; const s = chromaSegs(lastSeconds(tk, 1.2), tk.sr, [[0, 1.2]])[0];
      if (s) { L.chroma = s.c; const g = chordGuess(s.c); if (g) $('#lBig').textContent = g; L.sum = L.sum || new Array(12).fill(0); const m = Math.max(...s.c) || 1; s.c.forEach((v, j) => L.sum[j] += v / m); const k = keyOf(L.sum); $('#lSmall').textContent = 'KEY SO FAR: ' + keyName(k); }
    }
  } else if (tk.mic && sec > 0.5) {
    const kind = tk.track === 'bass' ? 'bass' : 'mel', tr = pitchTrack(lastSeconds(tk, 0.35), tk.sr, kind), fs = [];
    for (let i = Math.max(0, tr.n - 8); i < tr.n; i++) if (tr.f0[i] > 0 && tr.ap[i] < 0.3 && tr.rms[i] > 0.003) fs.push(69 + 12 * Math.log2(tr.f0[i] / 440));
    L.trace = L.trace || []; const m = fs.length >= 3 ? median(fs) : NaN; L.trace.push(m); if (L.trace.length > 120) L.trace.shift();
    if (!isNaN(m)) { const r = Math.round(m), sn = snapScale(r, A.P.key); $('#lBig').textContent = midiName(r, A.P.key); $('#lSmall').textContent = (sn === r ? 'IN ' : 'NEAR ' + midiName(sn, A.P.key) + ' · ') + keyName(A.P.key) + (A.P.keyAuto ? ' (SO FAR)' : ''); }
  }
}
function drawLive(tk) {
  const cv = $('#lViz'); if (!cv) return; const { g, w, h: H } = fitCanvas(cv), col = COL[tk.track], L = tk.live;
  g.clearRect(0, 0, w, H);
  if (tk.track === 'beat') {
    const r = L.r; if (!r || tk.pads.length) { // the taps as dots on a moving line
      const now = heardTime(); g.fillStyle = col; for (const e of tk.pads) { const x = w - (now - e.t) * 120; if (x < 0) continue; g.fillRect(x, e.pad === 0 ? H * 0.65 : e.pad === 4 ? H * 0.15 : H * 0.4, 4, H * 0.2); } return;
    }
    const p = r.pattern, n = p.spb * p.beats, cw = w / n, rh = H / 3;
    [[0], [1, 3], [4, 5]].forEach((rs, ri) => { for (let i = 0; i < n; i++) { const v = Math.max(...rs.map(q => p.v[q][i])); g.fillStyle = v ? alpha(col, [0, .35, .7, 1][v]) : alpha(COL.line, 0.5); g.fillRect(i * cw + 1, ri * rh + 2, cw - 2, rh - 4); } });
  } else if (tk.track === 'chords') {
    beatDots(g, w, col);
    const c = L.chroma; if (!c) return; const m = Math.max(...c) || 1, bw = w / 12;
    for (let j = 0; j < 12; j++) { const v = c[j] / m; g.fillStyle = scalePcs(A.P.key).includes(j) ? col : alpha(col, 0.4); g.fillRect(j * bw + 2, H - v * (H - 16), bw - 4, v * (H - 16)); g.fillStyle = COL.dim; g.font = '13px "VT323", monospace'; g.fillText(NN[j], j * bw + 3, 11); }
  } else {
    beatDots(g, w, col);
    const P = A.P, sn = stepNow();
    if (sn >= 0 && P.chords.list.length) { const pcs = chordPcs(P.key, chordAt(P, sn % loopSteps(P))), key = pcs.join(); if (key !== L.chKey) { L.chKey = key; document.querySelectorAll('#lPads .key').forEach(b => b.classList.toggle('inch', pcs.includes(mod12(+b.dataset.m)))); } }
    if (tk.pads.length || !L.trace) {   // the keys played, on a moving line
      const now = heardTime(), ms = tk.pads.filter(e => e.m !== undefined); if (!ms.length) return;
      const lo = Math.min(...ms.map(e => e.m)) - 2, hi = Math.max(lo + 12, Math.max(...ms.map(e => e.m)) + 2);
      g.fillStyle = col; for (const e of ms) { const x0 = w - (now - e.t0) * 90, x1 = w - (now - (e.t1 || now)) * 90; if (x1 < 0) continue; g.fillRect(Math.max(0, x0), 14 + (hi - e.m) / (hi - lo) * (H - 20), Math.max(3, x1 - x0), 4); }
      return;
    }
    const tr = L.trace; if (!tr || !tr.length) return; const ok = tr.filter(v => !isNaN(v)); if (!ok.length) return;
    let lo = Math.min(...ok) - 3, hi = Math.max(...ok) + 3; if (hi - lo < 14) { const c = (hi + lo) / 2; lo = c - 7; hi = c + 7; }
    const sc = scalePcs(A.P.key); for (let m = Math.ceil(lo); m <= hi; m++) if (sc.includes(mod12(m))) { g.fillStyle = alpha(COL.line, mod12(m) === A.P.key.root ? 1 : 0.5); g.fillRect(0, H - (m - lo) / (hi - lo) * H, w, 1); }
    g.fillStyle = col; tr.forEach((v, i) => { if (!isNaN(v)) g.fillRect(i * w / 120, H - (v - lo) / (hi - lo) * H - 2, w / 120 + 1, 4); });
  }
}

// ---------------------------------------------------------------------------------------- start
function boot() {
  E.onCreate = () => { for (const t of TRACKS) E.G.bus[t].gain.value = A.P[t].vol ?? 1; };
  A.set = Object.assign({ vary: 0.2, guide: 'CLICK', lat: 0.1, latTested: false, theme: 'auto', meter: 'AUTO' }, store.get('settings', {}));
  applyTheme(); matchMedia('(prefers-color-scheme: light)').addEventListener('change', applyTheme);
  // on error.blue: a way back to the ERROR-DOS menu
  if (/(^|\.)error\.blue$|workers\.dev$/.test(location.hostname) || (/^https?:$/.test(location.protocol) && location.pathname.startsWith('/beat'))) $('#back').classList.remove('hidden');
  const saved = store.get('current', null);
  A.P = revive(saved);
  buildCards(); renderTop(); renderCards();
  $('#play').addEventListener('click', () => { ensureAudio(); if (E.playing) stopLoop(); else startLoop(() => A.P); renderTop(); });
  for (const id of ['#gear', '#bpmBtn', '#keyBtn', '#meterBtn']) $(id).addEventListener('click', () => { ensureAudio(); openSettings(); });
  $('#sheetClose').addEventListener('click', closeSheet);
  $('#sheet').addEventListener('click', e => { if (e.target.id === 'sheet') closeSheet(); });
  $('#lStop').addEventListener('click', finishListen);
  $('#lX').addEventListener('click', cancelListen);
  $('#lRec').addEventListener('click', () => { A.fileFor = A.take && A.take.track; $('#recIn').click(); });
  $('#lFile').addEventListener('click', () => { A.fileFor = A.take && A.take.track; $('#fileIn').click(); });
  for (const id of ['#recIn', '#fileIn']) $(id).addEventListener('change', e => { const f = e.target.files[0]; e.target.value = ''; fileTake(f); });
  $('#jsonIn').addEventListener('change', async e => { const f = e.target.files[0]; e.target.value = ''; if (!f) return; try { loadProject(revive(JSON.parse(await f.text()))); toast('LOADED ' + A.P.name); } catch (x) { toast('NOT A BEAT-CUBE SONG FILE'); } });
  $('#demoBtn').addEventListener('click', () => { ensureAudio(); loadProject(demoProject()); startIfStopped(); toast(A.P.name + ' · ' + keyName(A.P.key)); });
  $('#exportBtn').addEventListener('click', () => { ensureAudio(); exportZip(); });
  $('#saveBtn').addEventListener('click', () => { const s = store.get('songs', {}); s[A.P.name] = serialize(A.P); toast(store.set('songs', s) ? 'SAVED ' + A.P.name : 'COULD NOT SAVE HERE'); });
  document.addEventListener('visibilitychange', () => { if (document.hidden && A.take) cancelListen(); });
  try { if (window.claude && window.claude.use) window.claude.use('downloads').then(d => { A.dl = d; }).catch(() => {}); } catch (e) {}
  if (document.fonts && document.fonts.ready) document.fonts.ready.then(() => renderCards());
  requestAnimationFrame(frame);
  if (!saved) setTimeout(() => toast('HOLD A TRACK TO LISTEN · DOUBLE TAP TO VARY · TAP TO EDIT · DEMO TO HEAR ONE', 7000), 600);
}
boot();
