// ===== gen: parts made from music theory (and fitting what was heard into the bars and the key) =====
let rngS = 1234567;
const rnd = () => ((rngS = (rngS * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);
const pick = a => a[Math.floor(rnd() * a.length)];

// how a style plays its chords and its bass (positions and lengths in beats)
const CHORD_RHY = {
  HOLD: [[0, 4, 1]], PIANO: [[0, 2, 1], [2, 2, .8]], STRUM: [[0, 1, 1], [1, .5, .7], [1.5, .5, .6], [2.5, .5, .8], [3, .5, .6], [3.5, .5, .7]],
  STABS: [[.5, .25, .9], [1.5, .25, .8], [2.5, .25, .9], [3.5, .25, .8]], SKANK: [[1, .3, .9], [3, .3, .9]], ARP: 'arp',
  WALTZ: [[1, .8, .7], [2, .8, .7]], NEOSOUL: [[0, 1.5, 1], [1.75, 2.25, .8]],
};
const CHORD_RHY_NAMES = ['AUTO', 'HOLD', 'PIANO', 'STRUM', 'STABS', 'SKANK', 'ARP', 'WALTZ', 'NEOSOUL'];
// the style's chord rhythm -> [rhythm, instrument]
const STYLE_CHORDS = { STRUM: ['STRUM', 'GUITAR'], PIANO: ['PIANO', 'PIANO'], STABS: ['STABS', 'PIANO'], EPIANO: ['NEOSOUL', 'EPIANO'], PAD: ['HOLD', 'PAD'], STRINGS: ['HOLD', 'STRINGS'], SKANK: ['SKANK', 'ORGAN'], WALTZ: ['WALTZ', 'PIANO'], ARP: ['ARP', 'CHIP'] };
// bass: [beat, length, what]: R root, 5 fifth, O octave, 3 third, 6 sixth, A a step leading to the next chord
const BASS_RHY = {
  ROCK: [[0, .5, 'R'], [.5, .5, 'R'], [1, .5, 'R'], [1.5, .5, 'R'], [2, .5, 'R'], [2.5, .5, 'R'], [3, .5, 'R'], [3.5, .5, 'A']],
  POP: [[0, 1.5, 'R'], [1.5, .5, 'R'], [2, 1, '5'], [3, .5, 'R'], [3.5, .5, 'A']],
  FUNK: [[0, .25, 'R'], [.75, .25, 'O'], [1.5, .25, 'R'], [2, .25, 'R'], [2.5, .25, '5'], [3, .25, 'O'], [3.5, .25, 'A']],
  'HIP-HOP': [[0, 1.25, 'R'], [1.75, .5, 'R'], [2.5, 1.25, 'R']],
  TRAP: [[0, 2, 'R'], [2.5, 1.5, 'R']],
  HOUSE: [[.5, .4, 'R'], [1.5, .4, 'R'], [2.5, .4, 'R'], [3.5, .4, 'O']],
  DISCO: [[0, .4, 'R'], [.5, .4, 'O'], [1, .4, 'R'], [1.5, .4, 'O'], [2, .4, 'R'], [2.5, .4, 'O'], [3, .4, 'R'], [3.5, .4, 'O']],
  'DRUM&BASS': [[0, 2.5, 'R'], [2.5, 1.5, 'R']],
  REGGAE: [[0, .75, 'R'], [1, .5, '5'], [1.5, .5, 'O'], [2.5, .75, 'R'], [3.5, .5, 'A']],
  SHUFFLE: [[0, 1, 'R'], [1, 1, '3'], [2, 1, '5'], [3, 1, '6']],
  WALTZ: [[0, 1, 'R'], [2, 1, '5']],
  BOSSA: [[0, 1.5, 'R'], [1.5, .5, '5'], [2, 1.5, '5'], [3.5, .5, 'R']],
  BALLAD: [[0, 2, 'R'], [2, 2, '5']],
  PUNK: [[0, .5, 'R'], [.5, .5, 'R'], [1, .5, 'R'], [1.5, .5, 'R'], [2, .5, 'R'], [2.5, .5, 'R'], [3, .5, 'R'], [3.5, .5, 'R']],
  CHIPTUNE: [[0, .5, 'R'], [.5, .5, 'O'], [1, .5, 'R'], [1.5, .5, 'O'], [2, .5, '5'], [2.5, .5, 'O'], [3, .5, 'R'], [3.5, .5, 'A']],
};
const BASS_SOUNDS = ['SUB', '808', 'FINGER', 'SYNTH', 'ACID', 'REESE', 'CHIP'];
const CHORD_INST = ['PIANO', 'EPIANO', 'PAD', 'STRINGS', 'ORGAN', 'GUITAR', 'PLUCK', 'CHIP'];
const MEL_INST = ['PIANO', 'LEAD', 'PLUCK', 'BELL', 'FLUTE', 'STRINGS', 'EPIANO', 'VOICE', 'CHIP'];
const styleBassSound = s => ({ OCTAVE: 'SYNTH' })[STYLES[s].bass] || STYLES[s].bass;

// chords: segments = bars * per bar
function genProgression(key, style, bars, per) {
  const nm = STYLES[style].name;
  let pool = PROGS[key.mode];
  const like = { REGGAE: [[0, 3, 0, 4]], WALTZ: [[0, 3, 4, 0]], SHUFFLE: [[0, 3, 0, 4], [0, 0, 3, 0]], FUNK: [[0, 3, 0, 3], [0, 1, 0, 1]], TRAP: [[0, 5, 0, 6], [0, 5, 3, 4]], 'HIP-HOP': [[0, 5, 3, 4], [1, 4, 0, 5], [0, 3, 6, 2]] }[nm];
  if (like && rnd() < 0.7) pool = like;
  const p = pick(pool), n = bars * per, out = [];
  for (let i = 0; i < n; i++) out.push({ d: n === 1 ? p[0] : n === 2 ? p[i * 2] : p[Math.floor(i * 4 / n) % 4], q: null });
  if (n >= 8) out[n - 1] = { d: 4, q: null };                     // a long loop ends on V: back to the start
  return out;
}
// the chord playing at step s
function chordAt(P, s) { const segSteps = P.meter * P.spb * P.bars / P.chords.list.length; return P.chords.list[Math.min(P.chords.list.length - 1, Math.floor(s / segSteps))]; }

// the chord events of the loop: [step, length (steps), notes, velocity]
function chordEvents(P) {
  const key = P.key, list = P.chords.list; if (!list.length) return [];
  const voices = voiceChords(key, list, P.chords.instNow === 'PAD' || P.chords.instNow === 'STRINGS');
  const st = P.beat.style, rhyName = P.chords.rhythm === 'AUTO' ? STYLE_CHORDS[STYLES[st].chordRhythm][0] : P.chords.rhythm;
  const spb = P.spb, M = P.meter, barSteps = M * spb, segSteps = barSteps * P.bars / list.length, ev = [];
  const rhy = CHORD_RHY[rhyName] || CHORD_RHY.HOLD;
  for (let bar = 0; bar < P.bars; bar++) {
    if (rhy === 'arp') {
      for (let s = 0; s < barSteps; s++) { const g = bar * barSteps + s, ci = Math.floor(g / segSteps), v = voices[ci]; const seq = [...v, v[1] + 12]; ev.push([g, 1, [seq[s % seq.length] + 12], s % spb ? .6 : .9]); }
      continue;
    }
    let pats = rhy;
    if (M === 3 && rhyName !== 'WALTZ') pats = [[0, 3, 1]];
    if (M === 4 && rhyName === 'WALTZ') pats = CHORD_RHY.PIANO;
    for (const [b, l, v] of pats) {
      if (b >= M) continue;
      const g = bar * barSteps + Math.round(b * spb), ci = Math.floor(g / segSteps);
      let len = Math.max(1, Math.round(l * spb));
      const segEnd = (ci + 1) * segSteps; if (g + len > segEnd) len = segEnd - g;
      if (rhyName === 'HOLD') len = Math.min(segSteps, barSteps);
      ev.push([g, len, voices[ci], v]);
    }
    if (rhyName === 'HOLD' && segSteps < barSteps) ev.push([bar * barSteps + segSteps, segSteps, voices[Math.floor((bar * barSteps + segSteps) / segSteps)], .9]);
  }
  return ev;
}

// a bass line from the chords, in the style's rhythm
function genBass(P) {
  const key = P.key, st = STYLES[P.beat.style], rhy = BASS_RHY[st.name] || BASS_RHY.POP, spb = P.spb, M = P.meter, barSteps = M * spb, notes = [];
  const low = P.bass.soundNow === '808' || P.bass.soundNow === 'SUB' ? 31 : 36;
  const rootMidi = pc => { let m = low + mod12(pc - low); return m; };
  for (let bar = 0; bar < P.bars; bar++) for (const [b, l, w] of rhy) {
    if (b >= M) continue;
    const s = bar * barSteps + Math.round(b * spb), c = chordAt(P, s), r = rootMidi(chordRoot(key, c)), q = chordQual(key, c);
    let m = r;
    if (w === '5') m = r + 7; else if (w === 'O') m = r + 12; else if (w === '3') m = r + IV[q][1]; else if (w === '6') m = snapScale(r + 9, key);
    else if (w === 'A') { const nx = chordAt(P, (s + Math.round(l * spb)) % (barSteps * P.bars)), nr = rootMidi(chordRoot(key, nx)); m = nr === r ? r + 7 : snapScale(nr + (nr > r ? -1 : 1) * 2, key); if (m > r + 12) m -= 12; }
    notes.push({ s, l: Math.max(1, Math.round(l * spb)), m, v: b === 0 ? 1 : .85 });
  }
  return notes;
}

// a melody from the chords: a rhythm motif (bar 1 and 3 alike), chord notes on the strong steps, steps of the scale
// between, up then down, home at the end
const MEL_RHY = [[[0, 2], [2, 2], [4, 4], [10, 2], [12, 4]], [[0, 3], [3, 1], [4, 2], [6, 2], [8, 6]], [[2, 2], [4, 2], [6, 4], [12, 2], [14, 2]], [[0, 4], [4, 4], [8, 8]], [[0, 1], [1, 1], [2, 2], [4, 1], [5, 1], [6, 2], [8, 4], [14, 2]], [[0, 6], [6, 2], [8, 2], [10, 2], [12, 4]]];
function genMelody(P) {
  const key = P.key, spb = P.spb, M = P.meter, barSteps = M * spb, notes = [];
  const rA = pick(MEL_RHY), rB = pick(MEL_RHY), rEnd = MEL_RHY[3];
  const sc = n => n * barSteps / 16;
  let prev = 67 + mod12(key.root - 7) % 12; if (prev > 74) prev -= 12;
  for (let bar = 0; bar < P.bars; bar++) {
    const rr = bar === P.bars - 1 && P.bars > 1 ? rEnd : (bar % 2 ? rB : rA);
    const arch = Math.sin(Math.PI * (bar + 0.5) / P.bars) * 5;
    rr.forEach(([s0, l0], i) => {
      const s = bar * barSteps + Math.round(sc(s0)); if (Math.round(sc(s0)) >= barSteps) return;
      const c = chordAt(P, s), strong = (s % spb === 0), target = 70 + arch + (rnd() - 0.5) * 4;
      let m;
      if (strong) {
        // a note of the chord: towards where the line is going, not too far, and not the same note again and again
        const pcs = chordPcs(key, c); let bs = 1e9; m = prev;
        for (let q = prev - 7; q <= prev + 7; q++) if (pcs.includes(mod12(q))) { const sc = Math.abs(q - target) * 0.45 + Math.abs(q - prev) * 0.3 + (q === prev ? 2.2 : 0) + rnd() * 1.6; if (sc < bs) { bs = sc; m = q; } }
      }
      else { const dir = target > prev ? 1 : -1; m = snapScale(prev + dir * (rnd() < 0.7 ? 2 : 3), key, dir); }
      if (bar === P.bars - 1 && i === rr.length - 1) m = nearestPc(prev, [key.root, chordRoot(key, c)]);
      m = Math.max(62, Math.min(84, m));
      notes.push({ s, l: Math.max(1, Math.round(sc(l0))), m, v: strong ? 1 : .8 });
      prev = m;
    });
  }
  return notes;
}

// heard notes ({t0, t1, m}) into the loop's steps: in the key's scale, chord notes where it counts, overdubbing
// earlier passes. grid(t) -> step (fractional, from the loop's first step, any number of loops on)
function fitNotes(heard, grid, P, kind) {
  const key = P.key, L = P.meter * P.spb * P.bars, out = [];
  const lo = kind === 'bass' ? (P.bass.soundNow === '808' || P.bass.soundNow === 'SUB' ? 28 : 31) : 55, hi = kind === 'bass' ? 52 : 88;
  let prev = null;
  for (const n of heard) {
    const s0 = grid(n.t0), s1 = grid(n.t1);
    if (!isFinite(s0)) continue;
    let s = Math.round(s0), l = Math.max(1, Math.round(s1 - s0));
    const pos = ((s % L) + L) % L;
    let m = Math.round(n.m);
    // octave: the part's range, close to the last note
    if (kind === 'bass') { while (m > hi) m -= 12; while (m < lo) m += 12; if (prev !== null && Math.abs(m - 12 - prev) < Math.abs(m - prev) && m - 12 >= lo) m -= 12; }
    else { while (m < lo) m += 12; while (m > hi) m -= 12; }
    // in the scale; on a strong step (or a long note) a note of the chord when it is close
    m = snapScale(m, key, n.m > m ? 1 : -1);
    const c = P.chords.list.length ? chordAt(P, pos) : { d: 0, q: null };
    const strong = pos % P.spb === 0 || l >= P.spb;
    // a half step from a chord note clashes: onto the chord note. A whole step (a 6th, a 9th, a 4th) is kept, except where the chord changes
    if (strong && P[kind === 'bass' ? 'bass' : 'melody'].snapChord !== false && P.chords.list.length) {
      const cm = nearestPc(m, chordPcs(key, c)), d = Math.abs(cm - m), pc = chordAt(P, (pos - 1 + L) % L), change = pc.d !== c.d || pc.q !== c.q;
      if (d === 1 || (d === 2 && (change || kind === 'bass'))) m = cm;
    }
    // a new pass over the same steps replaces what was there
    for (let i = out.length - 1; i >= 0; i--) { const o = out[i]; if (o.pos < pos + l && pos < o.pos + o.l && o.s < s) out.splice(i, 1); }
    out.push({ s, pos, l: Math.min(l, L), m, v: clamp(n.e ? 0.6 + 0.4 * n.e / (heard.reduce((a, q) => Math.max(a, q.e || 0), 0) || 1) : .9, .5, 1) });
    prev = m;
  }
  // monophonic: a note ends where the next one starts
  const res = out.map(o => ({ s: o.pos, l: o.l, m: o.m, v: o.v })).sort((a, b) => a.s - b.s);
  for (let i = 0; i < res.length; i++) { const nx = res[i + 1]; if (nx && res[i].s + res[i].l > nx.s) res[i].l = Math.max(1, nx.s - res[i].s); if (res[i].s + res[i].l > L) res[i].l = L - res[i].s; }
  return res.filter((n, i) => !(res[i - 1] && res[i - 1].s === n.s));
}
