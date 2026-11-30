// ===== theory: keys, scales, chords, progressions, voicing, the drum styles =====
const NN = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
const SCALE = { maj: [0, 2, 4, 5, 7, 9, 11], min: [0, 2, 3, 5, 7, 8, 10] };
const QUAL = { maj: ['maj', 'min', 'min', 'maj', 'maj', 'min', 'dim'], min: ['min', 'dim', 'maj', 'min', 'maj', 'maj', 'maj'] };
// in a minor key the 5th chord is major (V, with the raised 7th): it pulls home to i
const ROMAN = { maj: ['I', 'ii', 'iii', 'IV', 'V', 'vi', 'vii'], min: ['i', 'ii', 'III', 'iv', 'V', 'VI', 'VII'] };
const IV = { maj: [0, 4, 7], min: [0, 3, 7], dim: [0, 3, 6], '7': [0, 4, 7, 10], m7: [0, 3, 7, 10], maj7: [0, 4, 7, 11], sus4: [0, 5, 7], sus2: [0, 2, 7] };
const QNAME = { maj: '', min: 'm', dim: 'dim', '7': '7', m7: 'm7', maj7: 'maj7', sus4: 'sus4', sus2: 'sus2' };
const mod12 = n => ((n % 12) + 12) % 12;
// note names as the key spells them: flats in F, Bb, Eb, Ab, Db major and D, G, C, F, Bb, Eb minor
const NNF = ['C', 'Db', 'D', 'Eb', 'E', 'F', 'Gb', 'G', 'Ab', 'A', 'Bb', 'B'];
const FLATK = { maj: [5, 10, 3, 8, 1], min: [2, 7, 0, 5, 10, 3] };
const pcName = (pc, k) => (k && FLATK[k.mode].includes(k.root) ? NNF : NN)[mod12(pc)];
const keyName = k => pcName(k.root, k) + (k.mode === 'min' ? ' MINOR' : ' MAJOR');
const keyShort = k => pcName(k.root, k) + (k.mode === 'min' ? 'm' : '');
const midiName = (m, k) => pcName(m, k) + (Math.floor(m / 12) - 1);
const mtof = m => 440 * Math.pow(2, (m - 69) / 12);

// a chord is {d: degree 0..6, q: quality (null = the key's own)}
function chordRoot(key, c) { return mod12(key.root + SCALE[key.mode][c.d]); }
function chordQual(key, c) { return c.q || QUAL[key.mode][c.d]; }
function chordPcs(key, c) { const r = chordRoot(key, c); return IV[chordQual(key, c)].map(i => mod12(r + i)); }
function chordName(key, c) { return pcName(chordRoot(key, c), key) + QNAME[chordQual(key, c)]; }
function chordRoman(key, c) {
  const q = chordQual(key, c); let r = ROMAN[key.mode][c.d];
  const up = q === 'maj' || q === '7' || q === 'maj7' || q === 'sus4' || q === 'sus2';
  r = up ? r.toUpperCase() : r.toLowerCase();
  return r + (q === 'dim' ? '°' : q === '7' || q === 'm7' ? '7' : q === 'maj7' ? 'M7' : q.startsWith('sus') ? q : '');
}
function scalePcs(key) { return SCALE[key.mode].map(i => mod12(key.root + i)); }
// the nearest note of the scale (ties: towards where it was heading)
function snapScale(m, key, prefer = 0) {
  const pcs = scalePcs(key); let best = m, bd = 99;
  for (let d = -2; d <= 2; d++) { if (pcs.includes(mod12(m + d)) && (Math.abs(d) < bd || (Math.abs(d) === bd && Math.sign(d) === prefer))) { bd = Math.abs(d); best = m + d; } }
  return best;
}
function nearestPc(m, pcs) { let best = m, bd = 99; for (let d = -6; d <= 6; d++) if (pcs.includes(mod12(m + d)) && Math.abs(d) < bd) { bd = Math.abs(d); best = m + d; } return best; }

// how chords like to follow each other (rows: from, columns: to; degrees 0..6). Functional harmony with pop loops:
// tonic -> predominant (IV, ii) -> dominant (V, vii) -> tonic; and I-V-vi-IV / vi-IV-I-V
const TRANS = {
  maj: [[.08, .10, .06, .26, .26, .20, .04], [.05, .04, .03, .10, .56, .07, .15], [.05, .05, .04, .30, .10, .41, .05], [.30, .10, .05, .08, .37, .07, .03],
        [.45, .03, .04, .15, .07, .23, .03], [.07, .20, .05, .40, .20, .05, .03], [.60, .02, .15, .03, .05, .13, .02]],
  min: [[.08, .06, .10, .20, .15, .23, .18], [.08, .04, .05, .08, .60, .05, .10], [.15, .03, .06, .25, .06, .27, .18], [.28, .05, .07, .06, .30, .08, .16],
        [.50, .02, .05, .10, .06, .22, .05], [.18, .04, .20, .14, .10, .04, .30], [.30, .02, .34, .06, .06, .20, .02]],
};
// loops that sound right (degrees), by mode
const PROGS = {
  maj: [[0, 4, 5, 3], [0, 5, 3, 4], [5, 3, 0, 4], [0, 3, 5, 4], [0, 3, 4, 3], [1, 4, 0, 0], [0, 2, 3, 4], [3, 0, 4, 5]],
  min: [[0, 5, 2, 6], [0, 3, 4, 0], [0, 6, 5, 6], [0, 3, 6, 2], [0, 5, 3, 4], [0, 6, 5, 4], [5, 6, 0, 0], [0, 3, 0, 4]],
};
const PROG_NAMES = { maj: ['I-V-vi-IV', 'I-vi-IV-V', 'vi-IV-I-V', 'I-IV-vi-V', 'I-IV-V-IV', 'ii-V-I', 'I-iii-IV-V', 'IV-I-V-vi'],
                     min: ['i-VI-III-VII', 'i-iv-V-i', 'i-VII-VI-VII', 'i-iv-VII-III', 'i-VI-iv-V', 'i-VII-VI-V', 'VI-VII-i', 'i-iv-i-V'] };

// voices that move as little as possible from one chord to the next (3 or 4 notes around middle C)
function voiceChords(key, chords, four) {
  let prev = null;
  return chords.map(c => {
    const pcs = chordPcs(key, c);
    const want = four && pcs.length === 3 ? [...pcs, pcs[0]] : pcs.slice(0, 4);
    let best = null, bs = 1e9;
    for (let inv = 0; inv < want.length; inv++) {
      const order = want.slice(inv).concat(want.slice(0, inv));
      for (let base = 50; base <= 62; base++) {
        // build upwards from the first note at or above base
        const v = []; let m = base;
        for (const pc of order) { while (mod12(m) !== pc) m++; v.push(m); m++; }
        if (v[v.length - 1] > 79) continue;
        let s = prev ? v.reduce((a, n, i) => a + Math.abs(n - (prev[i] ?? prev[prev.length - 1])), 0) : Math.abs(v[0] - 57) * 2;
        s += Math.abs((v[0] + v[v.length - 1]) / 2 - 64) * 0.4;           // stay near the middle
        if (s < bs) { bs = s; best = v; }
      }
    }
    prev = best; return best;
  });
}

// ----- the drum styles (as on the cube): K kick S snare R rim C clap H hat O open hat T tom hi L tom lo Y crash P perc
const DRUMS = ['KICK', 'SNARE', 'RIM', 'CLAP', 'HAT', 'OPEN', 'TOM HI', 'TOM LO', 'CRASH', 'PERC'];
const DLET = 'KSRCHOTLYP';
const KITS = ['808', '909', 'ROCK', 'LO-FI', 'CHIP'];
const STYLES = [
  ['ROCK', 2, 88, 152, 4, 4, 'K x.......x.x.....|S ....X.......X...|H X.x.X.x.X.x.X.x.', 'K x.......x.x...x.|S ....X.......X...|H X.x.X.x.X.x.X...|O ..............x.', 'K x.......x.....x.|S ....X.....x.x...|H X.x.X.x.........|T ........X.x.....|L ............X.x.', 'STRUM', 'FINGER', 'LEAD'],
  ['POP', 1, 92, 132, 4, 4, 'K x.....x...x.....|S ....x.......x...|C ....x.......x...|H XoxoXoxoXoxoXoxo', 'K x.....x...x...x.|S ....x.......x...|C ....x.......x...|H XoxoXoxoXoxoXo..|O ..............x.', 'K x.....x...x.....|S ....x...x.x.xoxX|C ....x...........|H XoxoXoxo........', 'PIANO', 'SYNTH', 'PLUCK'],
  ['FUNK', 2, 84, 120, 4, 4, 'K x..x..x...x..x..|S ....X..o.o..X..o|H XoxoXoxoXoxoXoxo', 'K x..x..x...x.x...|S ....X..o.o..X.o.|H XoxoXo..XoxoXoxo|O ......x.........', 'K x..x..x...x.....|S ....X..o.oooXoXo|H XoxoXoxoXoxo....|T ............x...|L ..............x.', 'STABS', 'FINGER', 'EPIANO'],
  ['HIP-HOP', 3, 72, 104, 4, 4, 'K x......x..x.....|S ....X.......X...|H x.x.x.x.x.x.x.x.', 'K x......x..x...x.|S ....X.......X..o|H x.x.x.x.x.x.x.xx', 'K x......x..x.....|S ....X.......X.xx|H x.x.x.x.x.x.....', 'EPIANO', '808', 'EPIANO'],
  ['TRAP', 0, 128, 172, 4, 4, 'K x.........x.....|C ........X.......|S ........x.......|H xxxxxxxxxxxxxxxx', 'K x.....x...x.....|C ........X.......|S ........x.......|H xxxxxxxXxxxxxXxX|O ..............x.', 'K x.......x.x.x.x.|C ........X.......|S ........x...xxxx|H XxXxXxXxXXXXXXXX', 'PAD', '808', 'BELL'],
  ['HOUSE', 1, 114, 134, 4, 4, 'K X...X...X...X...|C ....x.......x...|O ..x...x...x...x.|P oxooOxooOxooOxoo', 'K X...X...X...X...|C ....x.......x..o|O ..x...x...x...x.|P oxooOxooOxooOxoo|H x...x...x...x...', 'K X...X...X...X...|C ....x...x.x.xxxx|S ............oxxX|O ..x...x.........', 'STABS', 'SYNTH', 'PLUCK'],
  ['DISCO', 1, 104, 126, 4, 4, 'K X...X...X...X...|S ....x.......x...|O ..x...x...x...x.|H x.x.x.x.x.x.x.x.', 'K X...X...X...X...|S ....x.......x...|O ..x...x...x.x.x.|H x.x.x.x.x.x.x.x.|P ..o...o...o...o.', 'K X...X...X...X...|S ....x...x.x.xxxx|T ..........x.....|L ............x...|H x.x.x.x.........', 'STRINGS', 'OCTAVE', 'STRINGS'],
  ['DRUM&BASS', 1, 158, 190, 4, 4, 'K x.........x.....|S ....X.......X...|H x.x.x.x.x.x.x.x.', 'K x.........x..x..|S ....X..o....X...|H x.x.x.x.x.x.x.xx|O ......x.........', 'K x.........x.....|S ....X.x.x.xxX.xX|T ..........x.x...|H x.x.x.x.........', 'PAD', 'REESE', 'BELL'],
  ['REGGAE', 2, 62, 96, 4, 4, 'K ........x.......|R ........x.......|H x.x.x.x.x.x.x.x.', 'K ........x.......|R ....o...x.......|H x.x.x.x.x.x.x.xx|O ..............x.', 'K ........x.......|R ........x...x.x.|T ............xx..|L ..............xx|H x.x.x.x.x.x.....', 'SKANK', 'SUB', 'ORGAN'],
  ['SHUFFLE', 2, 76, 150, 3, 4, 'K x.....x.....|S ...X.....X..|H x.xx.xx.xx.x', 'K x.....x...x.|S ...X.....X..|H x.xx.xx.xx.x|O ...........x', 'K x.....x.....|S ...X.....xxx|H x.xx.x......|T ......x.x...|L .........xx.', 'STRUM', 'FINGER', 'LEAD'],
  ['WALTZ', 2, 72, 200, 4, 3, 'K x...........|S ....x...x...|H x.x.x.x.x.x.', 'K x.......x...|S ....x...x...|H x.x.x.x.x.x.|O ..........x.', 'K x...........|S ....x...xxxx|T ........x.x.|L ..........x.|H x.x.x.x.....', 'WALTZ', 'FINGER', 'PIANO'],
  ['BOSSA', 2, 104, 152, 4, 4, 'K x..xx..xx..xx..x|R x..x..x...x..x..|H oooooooooooooooo', 'K x..xx..xx..xx..x|R ..x..x...x..x...|H oooooooooooooooo', 'K x..xx..xx..xx..x|R x..x..x...x.x.x.|L ............x.x.|H oooooooo........', 'STRUM', 'FINGER', 'FLUTE'],
  ['BALLAD', 2, 50, 84, 4, 4, 'K x.......x.......|R ....x.......x...|H x.x.x.x.x.x.x.x.', 'K x.......x.x.....|R ....x.......x...|H x.x.x.x.x.x.x.x.', 'K x.......x.......|S ....x.......xxxx|T ...........x....|L ..............x.|H x.x.x.x.x.x.....', 'PIANO', 'SUB', 'PIANO'],
  ['PUNK', 2, 148, 220, 4, 4, 'K x...x...x...x...|S ..X...X...X...X.|H x.x.x.x.x.x.x.x.', 'K x...x...x.x.x...|S ..X...X...X...X.|Y x...............|H ..x.x.x.x.x.x.x.', 'K x...x...x.......|S ..X...X.x.x.XXXX|H x.x.x.x.........', 'STRUM', 'FINGER', 'LEAD'],
  ['CHIPTUNE', 4, 100, 160, 4, 4, 'K x.....x...x.....|S ....x.......x...|H x.x.x.x.x.x.x.x.|P ..x.......x..x..', 'K x.....x...x...x.|S ....x.......x...|H x.x.x.x.x.x.x.x.|P ..x...x...x..x.x', 'K x.....x...x.....|S ....x...x.x.xxxx|T ........x.x.....|L ............x.x.', 'ARP', 'CHIP', 'CHIP'],
].map(a => ({ name: a[0], kit: a[1], lo: a[2], hi: a[3], spb: a[4], beats: a[5], a: a[6], b: a[7], fill: a[8], chordRhythm: a[9], bass: a[10], lead: a[11] }));
const ST = Object.fromEntries(STYLES.map((s, i) => [s.name, i]));

function emptyPattern(spb, beats) { return { spb, beats, v: DRUMS.map(() => new Array(spb * beats).fill(0)) }; }
function patFromText(txt, spb, beats) {
  const p = emptyPattern(spb, beats);
  for (const line of txt.split('|')) {
    const t = DLET.indexOf(line[0]); if (t < 0) continue;
    const s = line.slice(2);
    for (let i = 0; i < spb * beats && i < s.length; i++) p.v[t][i] = s[i] === 'X' ? 3 : s[i] === 'x' ? 2 : s[i] === 'o' ? 1 : 0;
  }
  return p;
}
function stylePattern(i, which) { const s = STYLES[i]; return patFromText(which === 2 ? s.fill : which === 1 ? s.b : s.a, s.spb, s.beats); }
// AUTO: the style that fits what was heard
function autoStyle(h) {
  const b = h.bpm || 110;
  if (h.meter === 3) return ST.WALTZ;
  if (h.swing8 > 0.75 && b >= 96 && b <= 150) return ST.SHUFFLE;
  if (h.swing8 > 0.35 && b >= 70 && b < 106) return ST['HIP-HOP'];
  if (h.floor4 > 0.6 && b >= 104 && b <= 134) return b >= 116 ? ST.HOUSE : ST.DISCO;
  if (b >= 158) return h.bass > 0.42 ? ST['DRUM&BASS'] : ST.PUNK;
  if (b >= 136) return h.bass > 0.5 ? ST.TRAP : ST.ROCK;
  if (b < 72) return ST.BALLAD;
  if (b < 100) return (h.busy > 0.55 && b >= 84) ? ST.FUNK : (h.swing16 > 0.3 || h.bass > 0.45) ? ST['HIP-HOP'] : (b < 84 ? ST.BALLAD : ST.POP);
  if (b < 118) return h.busy > 0.55 ? ST.FUNK : h.bass > 0.5 ? ST.POP : ST.ROCK;
  return h.busy > 0.5 || h.bass > 0.5 ? ST.POP : ST.ROCK;
}
