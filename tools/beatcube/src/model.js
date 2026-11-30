// ===== model: the song (4 tracks), and what changes when one part changes =====
const TRACKS = ['beat', 'bass', 'chords', 'melody'];
const clonePat = p => p && { spb: p.spb, beats: p.beats, v: p.v.map(r => r.slice()) };
const loopSteps = P => P.meter * P.spb * P.bars;

function newProject(styleI = ST.POP) {
  const P = {
    v: 1, name: 'SONG 1', bpm: 100, meter: 4, spb: 4, bars: 4, swing: 0,
    key: { root: 9, mode: 'min' }, keyAuto: true,
    beat: { style: styleI, styleAuto: true, kit: STYLES[styleI].kit, kitAuto: true, src: 'STYLE', heard: null, pattern: null, varPat: null, fillPat: null, fills: true, mute: false, vol: 1, info: '' },
    bass: { sound: 'AUTO', soundNow: 'SYNTH', notes: [], snapChord: true, mute: false, vol: 1, oct: 0, timbre: null, made: '' },
    chords: { list: [], per: 1, rhythm: 'AUTO', inst: 'AUTO', instNow: 'PIANO', events: [], mute: false, vol: 1, timbre: null, made: '' },
    melody: { inst: 'AUTO', instNow: 'PIANO', notes: [], snapChord: true, mute: false, vol: 1, oct: 0, timbre: null, made: '' },
  };
  P.bpm = Math.round((STYLES[styleI].lo + STYLES[styleI].hi) / 2);
  P.spb = STYLES[styleI].spb; P.meter = STYLES[styleI].beats;
  buildBeat(P); update(P);
  return P;
}
// a demo: every part made from the style and the key
function demoProject() {
  const pickS = [ST.POP, ST['HIP-HOP'], ST.FUNK, ST.HOUSE, ST.REGGAE, ST.BOSSA, ST.TRAP, ST.ROCK, ST.DISCO, ST.CHIPTUNE][Math.floor(Math.random() * 10)];
  rngS = (Date.now() & 0xffffff) + 1;
  const P = newProject(pickS);
  P.key = { root: Math.floor(rnd() * 12), mode: rnd() < 0.55 ? 'min' : 'maj' };
  P.bpm = Math.round(STYLES[pickS].lo + rnd() * (STYLES[pickS].hi - STYLES[pickS].lo) * 0.7);
  P.name = 'DEMO ' + STYLES[pickS].name;
  update(P);
  P.chords.list = genProgression(P.key, P.beat.style, P.bars, P.chords.per); P.chords.made = 'THEORY';
  update(P);
  P.bass.notes = genBass(P); P.bass.made = 'THEORY';
  P.melody.notes = genMelody(P); P.melody.made = 'THEORY';
  update(P);
  return P;
}

// a pattern onto another grid (16ths/triplets, 3 or 4 beats): each hit goes to the nearest step of its beat
function fitPattern(p, spb, beats) {
  if (!p) return emptyPattern(spb, beats);
  if (p.spb === spb && p.beats === beats) return clonePat(p);
  const o = emptyPattern(spb, beats);
  for (let r = 0; r < 10; r++) for (let b = 0; b < beats; b++) {
    const sb = b % p.beats;                              // a beat the pattern does not have: one it has
    for (let j = 0; j < p.spb; j++) { const v = p.v[r][sb * p.spb + j]; if (!v) continue; const k = Math.min(spb - 1, Math.round(j * spb / p.spb)); const i = b * spb + k; o.v[r][i] = Math.max(o.v[r][i], v); }
  }
  return o;
}
// the drums from the style, from what was heard, or both
function buildBeat(P) {
  P.beat.varied = 0;
  const B = P.beat, a = fitPattern(stylePattern(B.style, 0), P.spb, P.meter), b = fitPattern(stylePattern(B.style, 1), P.spb, P.meter), f = fitPattern(stylePattern(B.style, 2), P.spb, P.meter);
  if (B.src === 'STYLE' || !B.heard) { B.pattern = a; B.varPat = b; B.fillPat = f; return; }
  const h = fitPattern(B.heard, P.spb, P.meter), n = P.spb * P.meter, half = Math.floor(n / 2);
  let main;
  if (B.src === 'HEARD') main = h;
  else {
    // MIX: what was heard plays the kick and the backbeat in the style's sounds; the style adds what was not heard
    main = clonePat(a);
    const hasK = h.v[0].some(v => v), hasS = h.v[1].some(v => v) || h.v[3].some(v => v), hasH = h.v[4].some(v => v);
    if (hasK) main.v[0] = h.v[0].slice();
    if (hasS) {
      const back = [1, 2, 3].filter(r => a.v[r].some(v => v)), sn = h.v[1].map((v, i) => Math.max(v, h.v[3][i]));
      (back.length ? back : [1]).forEach(r => main.v[r] = sn.slice());
      // ghost notes the style had stay (they are its feel)
      a.v[1].forEach((v, i) => { if (v === 1 && !main.v[1][i] && back.includes(1)) main.v[1][i] = 1; });
    }
    if (hasH && a.v[4].some(v => v)) main.v[4] = h.v[4].map((v, i) => Math.max(v, a.v[4][i] === 1 ? 1 : 0));
  }
  B.pattern = main;
  // variation: the bar again with the style's pickup on the last beat; fill: the bar, then the style's fill
  const vp = clonePat(main);
  if (B.src === 'MIX') for (const r of [0, 5]) for (let i = n - P.spb; i < n; i++) vp.v[r][i] = b.v[r][i];
  B.varPat = vp;
  const fp = clonePat(main); for (let r = 0; r < 10; r++) for (let i = half; i < n; i++) fp.v[r][i] = f.v[r][i];
  B.fillPat = fp;
}

// a new grid (16ths <-> triplets, 3 <-> 4 beats): the notes keep their place in the beat
function setGrid(P, spb, meter) {
  if (spb === P.spb && meter === P.meter) return;
  const os = P.spb, om = P.meter;
  for (const t of ['bass', 'melody']) {
    const out = [];
    for (const n of P[t].notes) {
      const beat = n.s / os, bar = Math.floor(beat / om), inBar = beat - bar * om;
      if (inBar >= meter) continue;
      out.push({ ...n, s: Math.round((bar * meter + inBar) * spb), l: Math.max(1, Math.round(n.l * spb / os)) });
    }
    P[t].notes = dedupe(out);
  }
  for (const k of ['pattern', 'varPat', 'fillPat']) P.beat[k] = fitPattern(P.beat[k], spb, meter);
  P.spb = spb; P.meter = meter;
}
const dedupe = ns => ns.sort((a, b) => a.s - b.s).filter((n, i, a) => !(a[i - 1] && a[i - 1].s === n.s));
// more or fewer bars: what is there repeats, or the end goes
function setBars(P, bars) {
  const L0 = loopSteps(P), ob = P.bars; P.bars = bars; const L = loopSteps(P);
  for (const t of ['bass', 'melody']) {
    const src = P[t].notes, out = [];
    for (let k = 0; k * L0 < L; k++) for (const n of src) { const s = n.s + k * L0; if (s < L) out.push({ ...n, s, l: Math.min(n.l, L - s) }); }
    P[t].notes = out;
  }
  const per = P.chords.per, list = P.chords.list;
  if (list.length) P.chords.list = Array.from({ length: bars * per }, (_, i) => ({ ...list[i % (ob * per)] }));
}
function setPer(P, per) {
  const old = P.chords.list, op = P.chords.per; P.chords.per = per;
  if (old.length) P.chords.list = Array.from({ length: P.bars * per }, (_, i) => ({ ...old[Math.floor(i * op / per)] }));
}

// a new key chosen by hand: every part moves with it (same steps of the scale)
function moveToKey(P, key) {
  const ok = P.key; if (ok.root === key.root && ok.mode === key.mode) return;
  let sh = mod12(key.root - ok.root); if (sh > 6) sh -= 12;
  for (const t of ['bass', 'melody']) P[t].notes.forEach(n => {
    const rel = mod12(n.m - ok.root), base = n.m - rel, sc = SCALE[ok.mode];
    let i = sc.indexOf(rel), up = 0;
    if (i < 0) { i = sc.findIndex(v => v > rel); if (i < 0) i = 0, up = 12; }
    n.m = base + up + sh + SCALE[key.mode][i];
  });
  P.key = { root: key.root, mode: key.mode };
}
// a key found by listening: the notes stay where they are, the chords keep their sound (named in the new key)
function adoptKey(P, key) {
  const ok = P.key; if (ok.root === key.root && ok.mode === key.mode) return;
  P.chords.list = P.chords.list.map(c => {
    const pcs = chordPcs(ok, c), root = pcs[0];
    let best = { d: 0, q: null }, bs = -1;
    for (let d = 0; d < 7; d++) { const nc = { d, q: null }, np = chordPcs(key, nc); const s = np.filter(p => pcs.includes(p)).length + (np[0] === root ? 1.5 : 0); if (s > bs) { bs = s; best = nc; } }
    if (c.q && chordRoot(key, best) === root) best.q = c.q;
    return best;
  });
  P.key = { root: key.root, mode: key.mode };
}
// the key from everything heard (+ the chroma of a new take)
function keyFromParts(P, extra) {
  const h = new Float32Array(12); let tot = 0;
  for (const t of ['bass', 'melody']) for (const n of P[t].notes) { h[mod12(n.m)] += n.l * (t === 'bass' ? 1.3 : 1); tot += n.l; }
  const seg = loopSteps(P) / Math.max(1, P.chords.list.length);
  if (P.chords.made === 'HEARD') for (const c of P.chords.list) chordPcs(P.key, c).forEach((pc, i) => { h[pc] += seg * (i ? 0.5 : 0.7); tot += seg * 0.5; });
  if (extra) { const s = extra.reduce((a, v) => a + v, 0) || 1; for (let j = 0; j < 12; j++) h[j] += extra[j] / s * Math.max(tot, 16) * 1.5; }
  if (!h.some(v => v > 0)) return null;
  return keyOf(Array.from(h));
}
// chords that fit the notes of the bass and the melody (when no chords were heard)
function harmonize(P) {
  const n = P.bars * P.chords.per, slot = loopSteps(P) / n;
  const segs = Array.from({ length: n }, () => ({ c: new Float32Array(12), b: new Float32Array(12), n: 1 }));
  for (const [t, w] of [['melody', 1], ['bass', 1.4]]) for (const nt of P[t].notes) for (let s = nt.s; s < nt.s + nt.l; s++) {
    const k = Math.floor(s / slot) % n, wt = w * (s % P.spb === 0 ? 1.6 : 1) * (s === nt.s ? 1.5 : 1);
    segs[k].c[mod12(nt.m)] += wt; if (t === 'bass') segs[k].b[mod12(nt.m)] += wt;
  }
  return chordsOf(segs.map(s => s.c.some(v => v) ? s : null), P.key);
}

// AUTO sounds: the one closest to what was heard, else the style's
function autoBass(P) {
  const st = STYLES[P.beat.style].name, t = P.bass.timbre, sb = styleBassSound(P.beat.style);
  if (!t) return sb;
  if (st === 'CHIPTUNE') return 'CHIP';
  const pluck = t.decay > 0.55, bright = t.bright;
  if (st === 'DRUM&BASS' && !pluck) return 'REESE';
  if (pluck) return bright < 0.22 ? (st === 'TRAP' || st === 'HIP-HOP' ? '808' : 'SUB') : bright > 0.55 && (st === 'HOUSE' || st === 'DISCO') ? 'ACID' : 'FINGER';
  return bright < 0.2 ? (st === 'TRAP' || st === 'HIP-HOP' ? '808' : 'SUB') : bright > 0.6 ? (st === 'HOUSE' ? 'ACID' : 'SYNTH') : sb === 'SUB' || sb === '808' ? 'SYNTH' : sb;
}
function autoChords(P) {
  const sc = STYLE_CHORDS[STYLES[P.beat.style].chordRhythm][1], t = P.chords.timbre;
  if (!t) return sc;
  const decaying = ['PIANO', 'GUITAR', 'EPIANO', 'PLUCK', 'CHIP'];
  if (t.decay > 0.55) return decaying.includes(sc) ? sc : t.bright > 0.5 ? 'GUITAR' : 'PIANO';
  return decaying.includes(sc) ? (t.bright > 0.5 ? 'ORGAN' : 'PAD') : sc;
}
function autoMelody(P) {
  const sl = STYLES[P.beat.style].lead, t = P.melody.timbre;
  if (!t) return sl;
  const plucky = ['PIANO', 'PLUCK', 'BELL', 'EPIANO', 'CHIP'];
  if (t.decay > 0.55) return plucky.includes(sl) ? sl : t.bright > 0.45 ? 'PLUCK' : 'PIANO';
  if (t.bright < 0.25) return 'FLUTE';
  return plucky.includes(sl) ? 'LEAD' : sl;
}
// everything that follows from the choices
function update(P) {
  const B = P.beat;
  if (B.kitAuto) B.kit = STYLES[B.style].kit;
  P.bass.soundNow = P.bass.sound === 'AUTO' ? autoBass(P) : P.bass.sound;
  P.chords.instNow = P.chords.inst === 'AUTO' ? autoChords(P) : P.chords.inst;
  P.melody.instNow = P.melody.inst === 'AUTO' ? autoMelody(P) : P.melody.inst;
  const n = P.bars * P.chords.per;
  if (P.chords.list.length && P.chords.list.length !== n) P.chords.list = Array.from({ length: n }, (_, i) => ({ ...P.chords.list[i % P.chords.list.length] }));
  P.chords.events = chordEvents(P);
  const L = loopSteps(P);
  for (const t of ['bass', 'melody']) P[t].notes = P[t].notes.filter(x => x.s >= 0 && x.s < L).map(x => ({ ...x, l: Math.max(1, Math.min(x.l, L - x.s)) }));
}
// a part's notes into the loop: replace what was there over the stretch the new take covers
function mergeNotes(old, add, from, len, L) {
  if (len >= L) return add;
  const inSpan = s => ((s - from) % L + L) % L < len;
  return dedupe([...old.filter(n => !inSpan(n.s)), ...add]);
}

// ---------------------------------------------------------------------------------------- saving
const store = {
  get(k, d) { try { const v = localStorage.getItem('beatcube.' + k); return v ? JSON.parse(v) : d; } catch (e) { return d; } },
  set(k, v) { try { localStorage.setItem('beatcube.' + k, JSON.stringify(v)); return true; } catch (e) { return false; } },
};
function serialize(P) { const c = JSON.parse(JSON.stringify(P)); c.chords.events = []; return c; }
function revive(o) {
  const P = newProject(); if (!o || o.v !== 1) return P;
  for (const k of ['name', 'bpm', 'meter', 'spb', 'bars', 'swing', 'key', 'keyAuto']) if (o[k] !== undefined) P[k] = o[k];
  for (const t of TRACKS) Object.assign(P[t], o[t] || {});
  if (!P.beat.pattern) buildBeat(P);
  update(P); return P;
}
