// ===== vary: change about a fifth of a part, the way a player would (double tap a track) =====
// Everything stays on the grid, in the key's scale; notes on the beat stay notes of the chord; the drums keep the
// kick on the one and the backbeat; chords are swapped for ones that do the same job and lead on the same way.
const R = () => Math.random();
function wpick(items, w) { let s = 0; for (const x of w) s += x; if (s <= 0) return null; let r = R() * s; for (let i = 0; i < items.length; i++) { r -= w[i]; if (r <= 0) return items[i]; } return items[items.length - 1]; }
function shuffle(a) { for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(R() * (i + 1)); [a[i], a[j]] = [a[j], a[i]]; } return a; }

// ---------------------------------------------------------------------------------------- drums
function varyPattern(P, pat, amt) {
  const spb = P.spb, n = spb * P.meter, v = pat.v, off = spb === 3 ? 2 : spb / 2;
  // the backbeat: the snare, clap or rim row with the most hits on beats (2 and 4, or 3 in a one-drop), and where
  const onBeats = r => v[r].filter((x, j) => x && j > 0 && j % spb === 0).length;
  const bRow = [1, 3, 2].reduce((a, r) => onBeats(r) > onBeats(a) ? r : a, 1);
  const bset = new Set(); v[bRow].forEach((x, j) => { if (x && j > 0 && j % spb === 0) bset.add(j); });
  const back = bset.size ? j => bset.has(j) : j => j % spb === 0 && ((P.meter === 4 && (j / spb) % 2 === 1) || (P.meter === 3 && j > 0));
  const hRow = v[4].some(x => x) ? 4 : v[9].some(x => x) ? 9 : 4;
  const hits = v.reduce((a, r) => a + r.filter(x => x).length, 0);
  let todo = clamp(Math.round(hits * amt), 2, 9), tries = 0;
  const free = (r, j) => !v[r][j];
  const where = (r, f) => { const out = []; for (let j = 0; j < n; j++) if (f(j)) out.push(j); return out; };
  // how likely a new hit is on each step: 8th off-beats, then the 16th before a beat, then the rest
  const pos = j => j % spb === off ? 3 : j % spb === spb - 1 ? 2 : j % spb === 0 ? 1.2 : 0.8;
  const ops = {
    kickAdd() { const c = where(0, j => free(0, j) && !back(j) && !v[bRow][j] && j > 0); const j = wpick(c, c.map(pos)); if (j === null) return false; v[0][j] = j % spb === off || j % spb === 0 ? 2 : 1; return true; },
    kickMove() { const c = where(0, j => v[0][j] && j > 0); if (!c.length) return false; const j = c[Math.floor(R() * c.length)], d = shuffle([-off, off, -1, 1]).find(d => { const k = j + d; return k > 0 && k < n && free(0, k) && !back(k) && !v[bRow][k]; }); if (d === undefined) return false; v[0][j + d] = v[0][j]; v[0][j] = 0; return true; },
    kickDrop() { const c = where(0, j => v[0][j] && j > 0 && j !== n / 2); if (c.length < 1 || where(0, j => v[0][j]).length < 3) return false; v[0][c[Math.floor(R() * c.length)]] = 0; return true; },
    ghost() { const c = where(bRow, j => free(bRow, j) && !back(j) && j % spb !== 0 && (back(j - 1) || back(j + 1) || j >= n - spb)); const j = wpick(c, c.map(j => j >= n - spb ? 2 : 1)); if (j === null) return false; v[bRow][j] = 1; return true; },
    snareEnd() { const c = where(bRow, j => free(bRow, j) && j >= n - spb && j % spb !== 0); if (!c.length) return false; v[bRow][c[Math.floor(R() * c.length)]] = 2; return true; },
    accent() { const c = where(hRow, j => v[hRow][j]); if (c.length < 2) return false; const j = c[Math.floor(R() * c.length)]; v[hRow][j] = v[hRow][j] === 3 ? 1 : v[hRow][j] === 1 ? 2 : (j % spb === 0 ? 3 : 1); return true; },
    hatAdd() { const c = where(hRow, j => free(hRow, j) && (v[hRow][j - 1] || v[hRow][j + 1])); const j = wpick(c, c.map(j => j % spb === off ? 2 : 1)); if (j === null) return false; v[hRow][j] = 1; return true; },
    hatDrop() { const c = where(hRow, j => v[hRow][j] && j % spb !== 0); if (c.length < 3) return false; v[hRow][c[Math.floor(R() * c.length)]] = 0; return true; },
    openHat() { if (v[5].filter(x => x).length >= 2) return false; const c = where(5, j => j % spb === off && free(5, j)); const j = wpick(c, c.map(j => j >= n - spb ? 3 : 1)); if (j === null) return false; v[5][j] = 2; v[4][j] = 0; return true; },
    perc() { const r = v[9].some(x => x) || R() < 0.5 ? 9 : R() < 0.5 ? 6 : 7; const c = where(r, j => free(r, j) && !v[0][j] && !v[bRow][j] && j % spb !== 0); const j = wpick(c, c.map(j => j >= n / 2 ? 2 : 1)); if (j === null) return false; v[r][j] = 1; return true; },
  };
  const names = Object.keys(ops), w = [3, 2, 1.2, 2.5, 1, 2.5, 2, 1, 1.2, 0.8];
  while (todo > 0 && tries++ < 60) if (ops[wpick(names, w)]()) todo--;
  return pat;
}
function varyBeat(P, amt) {
  const B = P.beat;
  varyPattern(P, B.pattern, amt);
  if (B.varPat) { B.varPat = clonePat(B.pattern); varyPattern(P, B.varPat, amt * 0.6); }     // the 2nd bar: a little more again
  if (B.fillPat) { const half = Math.floor(P.spb * P.meter / 2); for (let r = 0; r < 10; r++) for (let j = 0; j < half; j++) B.fillPat.v[r][j] = B.pattern.v[r][j]; }
  B.varied = (B.varied || 0) + 1;
  return 'BEAT VARIED';
}

// ---------------------------------------------------------------------------------------- notes (bass, melody)
// a note's chord, and whether its step is strong (on a beat)
const isStrong = (P, s) => s % P.spb === 0;
function chordTonesNear(P, s, m, lo, hi, span) { const pcs = chordPcs(P.key, chordAt(P, s)), out = []; for (let q = Math.max(lo, m - span); q <= Math.min(hi, m + span); q++) if (pcs.includes(mod12(q))) out.push(q); return out; }
function scaleTonesNear(P, m, lo, hi, span) { const pcs = scalePcs(P.key), out = []; for (let q = Math.max(lo, m - span); q <= Math.min(hi, m + span); q++) if (pcs.includes(mod12(q))) out.push(q); return out; }
// a note that sounds right at step s, close to where the line is (prev) and where it goes (next)
function goodNote(P, s, prev, next, cur, lo, hi, bass) {
  const strong = isStrong(P, s) || bass && s % P.spb === (P.spb === 3 ? 2 : P.spb / 2) && R() < 0.5;
  const c = strong ? chordTonesNear(P, s, cur, lo, hi, bass ? 12 : 7) : scaleTonesNear(P, cur, lo, hi, 4);
  const cand = c.filter(q => q !== cur); if (!cand.length) return cur;
  // close to the line, not the same note again, the root likes the bass on the beat
  const sc = q => Math.abs(q - (prev ?? cur)) * 0.5 + (next != null ? Math.abs(q - next) * 0.3 : 0) + (bass && strong && mod12(q - chordRoot(P.key, chordAt(P, s))) === 0 ? -1.5 : 0) + (q === prev ? 2 : 0) + (q === next ? 1 : 0) + R() * 3;
  return cand.reduce((a, q) => sc(q) < sc(a) ? q : a);
}
function tidyNotes(P, notes, lo, hi) {
  const L = loopSteps(P);
  notes = notes.filter(x => x.s >= 0 && x.s < L && x.l > 0).map(x => ({ ...x, m: Math.max(lo, Math.min(hi, x.m)), l: Math.min(x.l, L - x.s) }));
  notes = dedupe(notes);
  for (let i = 0; i + 1 < notes.length; i++) if (notes[i].s + notes[i].l > notes[i + 1].s) notes[i].l = Math.max(1, notes[i + 1].s - notes[i].s);
  // every note in the scale
  return notes.map(x => ({ ...x, m: scalePcs(P.key).includes(mod12(x.m)) ? x.m : snapScale(x.m, P.key) }));
}
function varyNotes(P, part, amt) {
  const T = P[part], bass = part === 'bass', lo = bass ? 28 : 55, hi = bass ? 55 : 88, spb = P.spb, off = spb === 3 ? 2 : spb / 2, bs = P.meter * spb;
  if (!P.chords.list.length) { P.chords.list = genProgression(P.key, P.beat.style, P.bars, P.chords.per); P.chords.made = 'THEORY'; update(P); }
  if (!T.notes.length) { rngS = (Date.now() & 0xffffff) + 1; T.notes = bass ? genBass(P) : genMelody(P); T.made = 'THEORY'; update(P); return (bass ? 'BASS' : 'MELODY') + ' MADE FROM THE CHORDS'; }
  let ns = T.notes.map(x => ({ ...x })).sort((a, b) => a.s - b.s);
  // which notes change: a fifth of them, the ones on the bar's first step less often
  const want = clamp(Math.round(ns.length * amt), 1, ns.length), idx = [];
  const w = ns.map(x => x.s % bs === 0 ? 0.3 : isStrong(P, x.s) ? 1 : 1.4);
  while (idx.length < want) { const i = wpick(ns.map((_, i) => i).filter(i => !idx.includes(i)), ns.map((_, i) => i).filter(i => !idx.includes(i)).map(i => w[i])); if (i === null) break; idx.push(i); }
  const add = [], drop = new Set();
  for (const i of idx) {
    const x = ns[i], prev = ns[i - 1]?.m, nx = ns[i + 1], next = nx?.m;
    const op = wpick(bass ? ['pitch', 'split', 'approach', 'octave', 'shift'] : ['pitch', 'split', 'passing', 'merge', 'early'], bass ? [4.5, 2, 1.5, 1, 1] : [4.5, 2, 1.5, 1, 1]);
    if (op === 'pitch') x.m = goodNote(P, x.s, prev, next, x.m, lo, hi, bass);
    else if (op === 'octave') { const o = x.m + (x.m + 12 <= hi && (R() < 0.6 || x.m - 12 < lo) ? 12 : -12); if (o >= lo && o <= hi && !isStrong(P, x.s)) x.m = o; else x.m = goodNote(P, x.s, prev, next, x.m, lo, hi, bass); }
    else if (op === 'split' && x.l >= 2) {
      // the second half: on the grid (8th if it can), a chord or passing note on the way to the next one
      const a = x.l >= 2 * off && (x.s + off) % off === 0 ? off * Math.max(1, Math.floor(x.l / off / 2)) : Math.floor(x.l / 2), s2 = x.s + a;
      const m2 = bass ? (R() < 0.5 ? x.m + (x.m + 12 <= hi ? 12 : 7 <= hi - x.m ? 7 : -5) : goodNote(P, s2, x.m, next, x.m, lo, hi, true)) : goodNote(P, s2, x.m, next, next != null ? Math.round((x.m + next) / 2) : x.m, lo, hi, false);
      add.push({ s: s2, l: x.l - a, m: m2, v: x.v * 0.9 }); x.l = a;
    }
    else if ((op === 'approach' || op === 'passing') && nx) {
      // a note just before the next one, a step of the scale away from it (leads into it)
      const gap = nx.s - (x.s + x.l), len = gap >= off ? off : x.l > off ? off : x.l > 1 ? 1 : 0;
      const s2 = nx.s - len;
      if (len && s2 > x.s) { if (gap < len) x.l = s2 - x.s; const dir = nx.m > x.m ? -1 : 1, m2 = snapScale(nx.m + dir * 2, P.key, -dir); add.push({ s: s2, l: len, m: Math.max(lo, Math.min(hi, m2)), v: x.v * 0.85 }); }
      else x.m = goodNote(P, x.s, prev, next, x.m, lo, hi, bass);
    }
    else if (op === 'merge' && nx && x.s + x.l === nx.s && !isStrong(P, nx.s) && nx.l <= off) { x.l += nx.l; drop.add(i + 1); }
    else if (op === 'early' && isStrong(P, x.s) && x.s % bs !== 0) {
      // an anticipation: the note comes an 8th early (a push)
      const s2 = x.s - off, pe = ns[i - 1]; if (s2 >= 0 && (!pe || pe.s + Math.min(pe.l, 1) <= s2)) { if (pe && pe.s + pe.l > s2) pe.l = s2 - pe.s; x.l += off; x.s = s2; }
    }
    else if (op === 'shift' && !isStrong(P, x.s)) { const d = R() < 0.5 ? 1 : -1, s2 = x.s + d; if (s2 > 0 && !ns.some(q => q !== x && q.s === s2)) x.s = s2; }
    else x.m = goodNote(P, x.s, prev, next, x.m, lo, hi, bass);
  }
  ns = ns.filter((_, i) => !drop.has(i)).concat(add);
  T.notes = tidyNotes(P, ns, lo, hi);
  // the steps on the beat stay on the chord (a note a half step off moves onto it)
  T.notes.forEach(x => { if (isStrong(P, x.s)) { const c = nearestPc(x.m, chordPcs(P.key, chordAt(P, x.s))); if (Math.abs(c - x.m) === 1 || (bass && x.s % bs === 0 && c !== x.m && Math.abs(c - x.m) <= 2)) x.m = c; } if (x.m > hi) x.m -= 12; if (x.m < lo) x.m += 12; });
  T.varied = (T.varied || 0) + 1;
  return (bass ? 'BASS' : 'MELODY') + ' VARIED';
}

// ---------------------------------------------------------------------------------------- chords
// chords that do the same job: home (I iii vi), away (ii IV), tension (V vii)
const FUNC = { maj: [0, 1, 0, 1, 2, 0, 2], min: [0, 1, 0, 1, 2, 0, 2] };
function varyChords(P, amt) {
  const C = P.chords, key = P.key;
  if (!C.list.length) { rngS = (Date.now() & 0xffffff) + 1; C.list = genProgression(key, P.beat.style, P.bars, C.per); C.made = 'THEORY'; update(P); return 'CHORDS MADE (' + C.list.map(c => chordName(key, c)).join(' ') + ')'; }
  const n = C.list.length, old = C.list.map(c => ({ ...c })), k = Math.max(1, Math.round(n * amt));
  const can = n === 1 ? [0] : shuffle([...Array(n).keys()].filter(i => i > 0)), changed = [];
  for (const i of can.slice(0, k)) {
    const cur = C.list[i], prev = C.list[(i - 1 + n) % n], next = C.list[(i + 1) % n], q = chordQual(key, cur), Tm = TRANS[key.mode];
    // colour (a 7th, a sus) now and then; else another chord that leads in and out as well
    if (R() < 0.3 && q !== 'dim') {
      const opts = q === 'maj' || q === '7' || q === 'maj7' || q === 'sus2' || q === 'sus4' ? (cur.d === 4 ? ['7', 'sus4'] : ['maj7', 'sus2', 'sus4']) : ['m7', 'sus2'];
      const nq = opts.filter(o => o !== cur.q); C.list[i] = { d: cur.d, q: nq[Math.floor(R() * nq.length)] };
    } else {
      const ds = [0, 1, 2, 3, 4, 5, 6].filter(d => d !== cur.d && !(QUAL[key.mode][d] === 'dim'));
      const ws = ds.map(d => Tm[prev.d][d] * Tm[d][next.d] * (FUNC[key.mode][d] === FUNC[key.mode][cur.d] ? 2.5 : 1) + 0.002);
      C.list[i] = { d: wpick(ds, ws), q: null };
    }
    changed.push(i);
  }
  // the bass and the melody follow: a chord note becomes the same note of the new chord; clashes on the beat resolve
  const L = loopSteps(P), slot = L / n;
  for (const part of ['bass', 'melody']) {
    const bass = part === 'bass', lo = bass ? 28 : 55, hi = bass ? 55 : 88;
    P[part].notes.forEach(x => {
      const i = Math.floor(x.s / slot); if (!changed.includes(i)) return;
      const op = chordPcs(key, old[i]), np = chordPcs(key, C.list[i]), mi = op.indexOf(mod12(x.m));
      if (bass && mi >= 0) { const pc = np[Math.min(mi, np.length - 1)]; let m = x.m - mod12(x.m - pc); if (m - x.m < -6) m += 12; if (m - x.m > 6) m -= 12; x.m = Math.max(lo, Math.min(hi, m)); }
      else if (isStrong(P, x.s) && !np.includes(mod12(x.m))) { const c = nearestPc(x.m, np); if (Math.abs(c - x.m) <= 2) x.m = c; }
    });
  }
  C.made = C.made === 'HEARD' || C.made === 'HEARD+EDIT' ? 'HEARD+VARIED' : 'VARIED';
  update(P);
  return 'CHORDS: ' + C.list.map((c, i) => changed.includes(i) ? '[' + chordName(key, c) + ']' : chordName(key, c)).join(' ');
}

function varyTrack(P, t, amt) {
  const msg = t === 'beat' ? varyBeat(P, amt) : t === 'chords' ? varyChords(P, amt) : varyNotes(P, t, amt);
  update(P); return msg;
}
