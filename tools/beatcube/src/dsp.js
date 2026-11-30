// ===== dsp: listening. Everything works on a recording (Float32Array, mono) =====
//  onsets()     10 ms frames: onset curve (log spectral flux), kick / snare / hat power jumps, level, chroma
//  tempoOf()    autocorrelation + comb over 1..4 beats, a soft preference around 120 BPM (or the song's tempo)
//  beatTrack()  the beats themselves (dynamic programming: on onsets, evenly spaced, allowed to drift a little)
//  barOf()      which beat is the one, 3 or 4 beats, swing, four-on-the-floor, busy, bass-heavy
//  drumPattern() the bar's steps from what was heard (music: band strengths; tapping: each hit low or high)
//  pitchTrack() YIN (FFT) -> notes()   chromaSegs() -> keyOf() / chordsOf()
const FFTT = {};
function fftT(n) {
  if (FFTT[n]) return FFTT[n];
  const c = new Float32Array(n / 2), s = new Float32Array(n / 2), r = new Uint32Array(n), bits = Math.log2(n);
  for (let i = 0; i < n / 2; i++) { c[i] = Math.cos(2 * Math.PI * i / n); s[i] = -Math.sin(2 * Math.PI * i / n); }
  for (let i = 0; i < n; i++) { let x = 0; for (let b = 0; b < bits; b++) if (i & (1 << b)) x |= 1 << (bits - 1 - b); r[i] = x; }
  return (FFTT[n] = { c, s, r });
}
function fft(re, im, inv) {
  const n = re.length, T = fftT(n);
  for (let i = 0; i < n; i++) { const j = T.r[i]; if (j > i) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (let len = 2; len <= n; len <<= 1) {
    const h = len >> 1, st = n / len;
    for (let i = 0; i < n; i += len) for (let j = 0; j < h; j++) {
      const wr = T.c[j * st], wi = inv ? -T.s[j * st] : T.s[j * st], a = i + j, b = a + h;
      const xr = re[b] * wr - im[b] * wi, xi = re[b] * wi + im[b] * wr;
      re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi;
    }
  }
  if (inv) for (let i = 0; i < n; i++) { re[i] /= n; im[i] /= n; }
}
const HANN = {};
function hann(n) { return HANN[n] || (HANN[n] = Float32Array.from({ length: n }, (_, i) => 0.5 - 0.5 * Math.cos(2 * Math.PI * i / n))); }
// low-pass (windowed sinc) and keep every f-th sample
function decimate(x, f, cutHz, sr) {
  const taps = 63, h = new Float32Array(taps), fc = (cutHz ? cutHz / sr : 0.45 / f);
  let sum = 0;
  for (let k = 0; k < taps; k++) { const d = k - (taps - 1) / 2, v = d === 0 ? 2 * fc : Math.sin(2 * Math.PI * fc * d) / (Math.PI * d); h[k] = v * (0.42 - 0.5 * Math.cos(2 * Math.PI * k / (taps - 1)) + 0.08 * Math.cos(4 * Math.PI * k / (taps - 1))); sum += h[k]; }
  for (let k = 0; k < taps; k++) h[k] /= sum;
  const n = Math.floor(x.length / f), y = new Float32Array(n), o = (taps - 1) >> 1;
  for (let i = 0; i < n; i++) { let s = 0; const c = i * f; for (let k = 0; k < taps; k++) { const j = c + k - o; if (j >= 0 && j < x.length) s += h[k] * x[j]; } y[i] = s; }
  return y;
}
const median = a => { const b = Array.from(a).sort((p, q) => p - q); return b.length ? b[b.length >> 1] : 0; };
const pct = (a, p) => { const b = Array.from(a).sort((x, y) => x - y); return b.length ? b[Math.min(b.length - 1, Math.floor(p * b.length))] : 0; };
const clamp = (x, a, b) => x < a ? a : x > b ? b : x;

// ----------------------------------------------------------------------------------------------- onsets
const ON_N = 2048;
function onsets(x, sr) {
  const N = ON_N, hop = Math.round(sr / 100), fps = sr / hop, binHz = sr / N, nb = 24;
  const F = Math.max(0, Math.floor((x.length - N) / hop) + 1);
  const lo = []; for (let b = 0; b <= nb; b++) { let k = Math.round(40 * Math.pow(250, b / nb) / binHz); k = Math.max(1, k); if (b && k <= lo[b - 1]) k = lo[b - 1] + 1; lo.push(Math.min(k, N / 2)); }
  const grp = b => { const f = 40 * Math.pow(250, (b + 0.5) / nb); return f < 130 ? 0 : (f > 1500 && f < 4800) ? 1 : f >= 4800 ? 2 : -1; };
  const odf = new Float32Array(F), low = new Float32Array(F), mid = new Float32Array(F), high = new Float32Array(F), lev = new Float32Array(F), cen = new Float32Array(F);
  const chroma = []; const chLo = Math.ceil(180 / binHz), chHi = Math.floor(2100 / binHz);
  const pcOf = []; for (let k = 0; k <= chHi; k++) pcOf[k] = mod12(Math.round(12 * Math.log2(k * binHz / 440)) + 9);
  const w = hann(N), re = new Float32Array(N), im = new Float32Array(N);
  const L = [new Float32Array(nb), new Float32Array(nb), new Float32Array(nb)], G = [[0, 0, 0], [0, 0, 0], [0, 0, 0]], gAvg = [1e-9, 1e-9, 1e-9];
  const nfl = new Float32Array(nb).fill(1e-9);
  for (let f = 0; f < F; f++) {
    const s0 = f * hop;
    for (let i = 0; i < N; i++) { re[i] = x[s0 + i] * w[i]; im[i] = 0; }
    fft(re, im);
    const P = new Float32Array(nb), g = [0, 0, 0]; let tot = 0, cw = 0;
    for (let b = 0; b < nb; b++) {
      let s = 0; for (let k = lo[b]; k < lo[b + 1]; k++) { const p = re[k] * re[k] + im[k] * im[k]; s += p; cw += p * k; }
      P[b] = s * 4 / (N * N); tot += P[b];
      const gi = grp(b); if (gi >= 0) g[gi] += P[b];
      nfl[b] = P[b] < nfl[b] ? nfl[b] + 0.2 * (P[b] - nfl[b]) : nfl[b] * 1.002;
    }
    cen[f] = tot > 0 ? (cw * 4 / (N * N)) / tot * binHz : 0;
    lev[f] = 10 * Math.log10(tot + 1e-12);
    const Lc = L[f % 3], L2 = L[(f + 1) % 3];
    for (let b = 0; b < nb; b++) Lc[b] = 10 * Math.log10(P[b] + 2 * nfl[b] + 1e-11);
    if (f >= 2) {
      let o = 0;
      for (let b = 0; b < nb; b++) { let pm = L2[b]; if (b) pm = Math.max(pm, L2[b - 1]); if (b < nb - 1) pm = Math.max(pm, L2[b + 1]); o += clamp(Lc[b] - pm, 0, 18); }
      odf[f] = o / nb;
    }
    const en = [low, mid, high];
    for (let i = 0; i < 3; i++) {
      const prev = Math.max(G[(f + 2) % 3][i], G[(f + 1) % 3][i]);
      gAvg[i] += 0.01 * (g[i] - gAvg[i]);
      en[i][f] = clamp(Math.max(0, g[i] - prev) / (gAvg[i] + 1e-10), 0, 20);
      G[f % 3][i] = g[i];
    }
    const ch = new Float32Array(12);
    for (let k = chLo; k <= chHi; k++) ch[pcOf[k]] += Math.sqrt(re[k] * re[k] + im[k] * im[k]);
    chroma.push(ch);
  }
  // frame f's middle is at (f*hop + N/2)/sr; the log flux peaks a little before the middle (measured with clicks)
  return { fps, hop, sr, n: F, odf, low, mid, high, lev, cen, chroma, t0: N / 2 / sr + 0.001 };
}
const frameTime = (on, f) => f / on.fps + on.t0;
const timeFrame = (on, t) => (t - on.t0) * on.fps;
function at(a, t) { if (t < 0 || t > a.length - 1) return 0; const i = Math.floor(t), f = t - i; return a[i] + ((a[i + 1] ?? a[i]) - a[i]) * f; }
function maxNear(a, t, r0, r1) { let m = 0; for (let d = r0; d <= r1; d++) m = Math.max(m, at(a, t + d)); return m; }
// single onsets: peaks of the curve over a moving threshold
function peaks(on, sens = 1) {
  const o = on.odf, n = on.n, out = [], W = Math.round(on.fps * 0.25), gap = Math.round(on.fps * 0.05);
  const glob = pct(o, 0.9);
  for (let f = 2; f < n - 2; f++) {
    if (!(o[f] >= o[f - 1] && o[f] > o[f + 1] && o[f] >= o[f - 2] && o[f] >= o[f + 2])) continue;
    let s = 0, c = 0; for (let k = Math.max(0, f - W); k < Math.min(n, f + W); k++) { s += o[k]; c++; }
    const thr = Math.max(s / c * 1.4 + 0.25, glob * 0.25 / sens);
    if (o[f] < thr) continue;
    if (out.length && f - out[out.length - 1] < gap) { if (o[f] > o[out[out.length - 1]]) out[out.length - 1] = f; continue; }
    out.push(f);
  }
  return out;
}

// the clear hits only: at least 35 % of a typical strong hit
function strongPeaks(on) {
  const pk = peaks(on); if (!pk.length) return pk;
  const ref = pct(pk.map(f => on.odf[f]), 0.8);
  return pk.filter(f => on.odf[f] >= ref * 0.35);
}
// is it tapping (hits with quiet between them) or music (sound all the time)?
function isTapping(on) {
  const [a0, a1] = activeSpan(on), lv = on.lev.slice(a0, a1 + 1);
  return pct(lv, 0.9) - median(lv) > 16 && strongPeaks(on).length >= 3;
}
// tapping: of the tempos that fit the hits' spacing, the one that puts the hits on a 16th grid best
function tapTempo(on, t, lo, hi) {
  const pk = strongPeaks(on); if (pk.length < 4) return t;
  const cands = [1, 0.75, 4 / 3, 0.5, 2, 2 / 3, 1.5].map(k => t.bpm * k).filter(b => b >= lo * 0.98 && b <= hi * 1.02);
  let best = t.bpm, bs = -1;
  for (const b of cands) {
    const beats = beatTrack(on, b); if (beats.length < 2) continue;
    let fit = 0;
    for (const f of pk) {
      let i = 0; while (i + 1 < beats.length && beats[i + 1] <= f) i++;
      const a = beats[i], z = beats[i + 1] ?? a + (beats[1] - beats[0]);
      const st = (f - a) / (z - a) * 4, e = Math.abs(st - Math.round(st));
      fit += e < 0.18 ? 1 - e : 0;
      if (Math.round(st) % 2) fit -= 0.12;                  // odd 16ths: less likely
    }
    const l2 = Math.log2(b / 110), s = fit / pk.length - 0.05 * l2 * l2 + (b === t.bpm ? 0.04 : 0);
    if (s > bs) { bs = s; best = b; }
  }
  return { bpm: best, conf: t.conf };
}

// ----------------------------------------------------------------------------------------------- tempo
function tempoOf(on, lo = 70, hi = 180, prefer = 0) {
  const o = on.odf, n = on.n, fps = on.fps;
  if (n < fps * 2.5) return { bpm: 0, conf: 0 };
  let mean = 0; for (let i = 0; i < n; i++) mean += o[i]; mean /= n;
  const y = Float32Array.from(o, v => v - mean);
  const lmax = Math.min(Math.round(4 * fps * 60 / 50), n - 50), acf = new Float32Array(lmax + 2);
  for (let L = 0; L <= lmax; L++) { let s = 0; for (let i = L; i < n; i++) s += y[i] * y[i - L]; acf[L] = s / (n - L); }
  if (acf[0] <= 0) return { bpm: 0, conf: 0 };
  for (let L = lmax; L >= 0; L--) acf[L] /= acf[0];
  const comb = P => { const W = [1, .8, .6, .45]; let s = 0, ws = 0; for (let m = 1; m <= 4; m++) { const L = P * m; if (L > lmax - 1) break; const i = Math.floor(L), f = L - i; s += W[m - 1] * (acf[i] + (acf[i + 1] - acf[i]) * f); ws += W[m - 1]; } return ws ? s / ws : 0; };
  let best = -1, bb = 0, braw = 0, sum = 0, cnt = 0;
  for (let b = 50; b <= 240; b += 0.5) {
    const P = fps * 60 / b; if (P > lmax) continue;
    const raw = comb(P), l2 = Math.log2(b / 120);
    let wgt = Math.exp(-0.5 * l2 * l2 / 0.72);
    if (prefer) { const d = Math.log2(b / prefer); wgt *= 1 + 1.5 * Math.exp(-0.5 * d * d / 0.0016); }
    const s = raw * wgt; sum += raw; cnt++;
    if (s > best) { best = s; bb = b; braw = raw; }
  }
  if (!bb) return { bpm: 0, conf: 0 };
  { const y0 = comb(fps * 60 / (bb - 0.5)), y1 = comb(fps * 60 / bb), y2 = comb(fps * 60 / (bb + 0.5)), d = y0 - 2 * y1 + y2; if (d < 0) { const k = 0.5 * (y0 - y2) / d; if (k > -1 && k < 1) bb += 0.5 * k; } }
  let bpm = bb; while (bpm > hi * 1.01) bpm /= 2; while (bpm < lo * 0.99) bpm *= 2;
  return { bpm, conf: clamp((braw - sum / cnt) / 0.22, 0, 1) };
}

// ----------------------------------------------------------------------------------------------- the beats (DP)
function beatTrack(on, bpm) {
  const n = on.n, P = on.fps * 60 / bpm; if (n < P * 2) return [];
  let m = 0, v = 0; for (let i = 0; i < n; i++) m += on.odf[i]; m /= n; for (let i = 0; i < n; i++) v += (on.odf[i] - m) ** 2;
  const sd = Math.sqrt(v / n) || 1, o = Float32Array.from(on.odf, x => x / sd);
  const sc = new Float32Array(n), bk = new Int32Array(n).fill(-1), tight = 300;
  for (let t = 0; t < n; t++) {
    let best = -1e9, bi = -1;
    for (let p = Math.max(0, Math.round(t - 2 * P)); p <= t - Math.round(P / 2); p++) { const r = Math.log((t - p) / P), s = sc[p] - tight * r * r; if (s > best) { best = s; bi = p; } }
    sc[t] = o[t] + (bi >= 0 ? Math.max(0, best) : 0); bk[t] = best > 0 ? bi : -1;
  }
  let e = n - 1, bs = -1e9; for (let t = Math.max(0, Math.floor(n - P)); t < n; t++) if (sc[t] > bs) { bs = sc[t]; e = t; }
  const b = []; while (e >= 0) { b.unshift(e); e = bk[e]; }
  // fill in front if the chain stopped early (quiet start)
  while (b.length && b[0] - P > 0) b.unshift(b[0] - P);
  return b;
}
// the part of the recording with sound in it
function activeSpan(on) {
  const g = pct(on.lev, 0.95) - 30; let a = 0, z = on.n - 1;
  while (a < on.n && on.lev[a] < g) a++; while (z > a && on.lev[z] < g) z--;
  return [a, z];
}

// ----------------------------------------------------------------------------------------------- the bar, the feel
function barOf(on, beats, meterMode, tapping) {
  const nB = beats.length, F = [];
  for (let i = 0; i < nB; i++) {
    const t = beats[i], tp = i ? beats[i - 1] : t - (beats[1] - beats[0] || 50), tn = i < nB - 1 ? beats[i + 1] : t + (t - tp);
    const k = maxNear(on.low, t, -2, 3), s = maxNear(on.mid, t, -2, 3), h = maxNear(on.high, t, -2, 3);
    // chord change: the chroma of the beat after against the beat before
    const mc = (a, b) => { const c = new Float32Array(12); let n = 0; for (let f = Math.max(0, Math.ceil(a)); f < Math.min(on.n, b); f++) { for (let j = 0; j < 12; j++) c[j] += on.chroma[f][j]; n++; } return n ? c : null; };
    const A = mc(t, tn), B = mc(tp, t); let nov = 0;
    if (A && B) { let ab = 0, aa = 0, bb = 0; for (let j = 0; j < 12; j++) { ab += A[j] * B[j]; aa += A[j] * A[j]; bb += B[j] * B[j]; } nov = aa > 0 && bb > 0 ? 1 - ab / Math.sqrt(aa * bb) : 0; }
    const loud = at(on.lev, t) > pct(on.lev, 0.9) - 25;
    F.push({ k, s, h, nov, loud });
  }
  const use = F.map((f, i) => i).filter(i => F[i].loud);
  const mean = key => (use.reduce((a, i) => a + F[i][key], 0) / Math.max(1, use.length)) || 1e-6;
  const mk = mean('k'), ms = mean('s'), mh = mean('h'), mn = mean('nov') + 1e-6;
  // 3 or 4 beats: does the bar repeat every 3 or every 4?
  let meter = meterMode === 3 ? 3 : 4;
  if (!meterMode && !tapping && use.length >= 12) {
    const f = use.map(i => F[i].k / mk + F[i].nov / mn * 1.5 + 0.5 * F[i].s / ms), m = f.reduce((a, b) => a + b) / f.length;
    const y = f.map(v => v - m), v = y.reduce((a, b) => a + b * b, 0) || 1;
    const c = L => { let s = 0; for (let j = L; j < y.length; j++) s += y[j] * y[j - L]; return s / v * y.length / (y.length - L); };
    if (0.6 * c(3) + 0.4 * c(6) - (0.6 * c(4) + 0.4 * c(8)) > 0.3) meter = 3;
  }
  const M = meter, score = new Array(M).fill(0);
  for (let a = 0; a < M; a++) for (const i of use) {
    const p = ((i - a) % M + M) % M, K = Math.min(F[i].k / mk, 2.5), S = Math.min(F[i].s / ms, 2.5), N = Math.min(F[i].nov / mn, 2.5);
    if (M === 4) score[a] += ((p & 1) ? -K : p === 0 ? K : 0.7 * K) + ((p & 1) ? S : -S) * 0.8 + (p === 0 ? 1.4 * N : p === 2 ? 0.3 * N : -0.2 * N);
    else score[a] += (p === 0 ? K : -0.5 * K) + (p === 0 ? -0.4 * S : 0.2 * S) + (p === 0 ? 1.4 * N : -0.2 * N);
  }
  let down = 0; for (let a = 1; a < M; a++) if (score[a] > score[down]) down = a;
  // what kind of beat: kicks on every beat? low-heavy? busy 16ths? swing?
  const kp = new Array(M).fill(0), kn = new Array(M).fill(0);
  for (const i of use) { const p = ((i - down) % M + M) % M; kp[p] += F[i].k; kn[p]++; }
  const kv = kp.map((s, p) => kn[p] ? s / kn[p] : 0);
  let floor4 = 0;
  if (M === 4) { const a = kv[0] + kv[2], b = kv[1] + kv[3]; floor4 = Math.max(a, b) > 0 ? Math.min(a, b) / Math.max(a, b) : 0; }
  const sw = new Float32Array(24);
  for (let i = 0; i + 1 < nB; i++) { if (!F[i].loud) continue; const a = beats[i], b = beats[i + 1]; for (let f = Math.ceil(a); f < b; f++) { const ph = (f - a) / (b - a), v = on.mid[f] + on.high[f]; sw[Math.min(23, Math.floor(ph * 24))] += v; } }
  const base = median(sw), p0 = Math.max(sw[0], sw[1], sw[23]) || 1e-9;
  const peakIn = (a, b) => { let bi = a; for (let i = a; i <= b; i++) if (sw[i] > sw[bi]) bi = i; return bi; };
  const i8 = peakIn(11, 17), swing8 = sw[i8] > base * 1.8 && sw[i8] > 0.12 * p0 ? clamp((i8 / 24 - 0.5) / (0.6667 - 0.5), 0, 1) : 0;
  const i16 = peakIn(5, 9), swing16 = sw[i16] > base * 1.8 && sw[i16] > 0.15 * p0 ? clamp((i16 / 24 - 0.25) / (0.3333 - 0.25), 0, 1) : 0;
  const busy = clamp((sw[6] + sw[5] + sw[7] + sw[18] + sw[17] + sw[19]) / (sw[0] + sw[1] + sw[23] + sw[12] + sw[11] + sw[13] + 1e-9) / 1.2, 0, 1);
  return { meter, down, floor4, swing8, swing16, busy, bass: mk / (mk + ms + mh) };
}

// ----------------------------------------------------------------------------------------------- the drums heard
// steps of each beat (spb), averaged over all bars heard. Music: kick / snare / hat strengths at each step.
// Tapping (finger drumming, a table, a pen): every hit sorted low (kick) or high (snare) by its brightness.
function drumPattern(on, beats, bar, spb) {
  const M = bar.meter, nS = M * spb, nB = beats.length;
  const [a0, a1] = activeSpan(on);
  const gap = pct(on.lev.slice(a0, a1 + 1), 0.9) - median(on.lev.slice(a0, a1 + 1));
  const pk = strongPeaks(on).filter(f => f >= a0 && f <= a1);
  const tapping = gap > 16 && pk.length >= 3;
  const grid = [];                                        // [time (frames), step in bar, bar no]
  for (let i = 0; i + 1 < nB; i++) {
    const p = ((i - bar.down) % M + M) % M, barNo = Math.floor((i - bar.down) / M);
    for (let j = 0; j < spb; j++) grid.push([beats[i] + (beats[i + 1] - beats[i]) * j / spb, p * spb + j, barNo]);
  }
  const v = DRUMS.map(() => new Array(nS).fill(0));
  const bars = new Set(grid.filter(g => g[0] >= a0 - 2 && g[0] <= a1 + 2).map(g => g[2]));
  const nBars = Math.max(1, bars.size);
  if (tapping) {
    // each hit: its brightness (log centroid); two groups if they really differ
    const hits = pk.map(f => ({ f, c: Math.log2(Math.max(50, maxNear(on.cen, f, 0, 2))) }));
    let lo = Math.min(...hits.map(h => h.c)), hi = Math.max(...hits.map(h => h.c));
    for (let it = 0; it < 12; it++) { const A = hits.filter(h => Math.abs(h.c - lo) <= Math.abs(h.c - hi)), B = hits.filter(h => Math.abs(h.c - lo) > Math.abs(h.c - hi)); if (A.length) lo = A.reduce((s, h) => s + h.c, 0) / A.length; if (B.length) hi = B.reduce((s, h) => s + h.c, 0) / B.length; }
    const two = hi - lo > 0.45;
    const cnt = [new Array(nS).fill(0), new Array(nS).fill(0)];
    for (const h of hits) {
      let best = null, bd = 1e9; for (const g of grid) { const d = Math.abs(g[0] - h.f); if (d < bd) { bd = d; best = g; } }
      if (!best || bd > (beats[1] - beats[0]) / spb * 0.6) continue;
      let cls = two ? (Math.abs(h.c - lo) <= Math.abs(h.c - hi) ? 0 : 1) : -1;
      if (cls < 0) { const beat = Math.floor(best[1] / spb), on1 = best[1] % spb === 0; cls = (M === 4 ? (on1 && (beat === 1 || beat === 3)) : (on1 && beat > 0)) ? 1 : 0; }
      cnt[cls][best[1]]++;
    }
    for (let s = 0; s < nS; s++) {
      const k = cnt[0][s] / nBars, sn = cnt[1][s] / nBars;
      if (k >= 0.45) v[0][s] = k > 0.8 ? 3 : 2; else if (k >= 0.25) v[0][s] = 1;
      if (sn >= 0.45) v[1][s] = sn > 0.8 ? 3 : 2; else if (sn >= 0.25) v[1][s] = 1;
    }
  } else {
    const acc = [new Array(nS).fill(0), new Array(nS).fill(0), new Array(nS).fill(0)], n = new Array(nS).fill(0);
    for (const g of grid) { if (g[0] < a0 || g[0] > a1) continue; acc[0][g[1]] += maxNear(on.low, g[0], -1, 2); acc[1][g[1]] += maxNear(on.mid, g[0], -1, 2); acc[2][g[1]] += maxNear(on.high, g[0], -1, 2); n[g[1]]++; }
    const rows = [0, 1, 4];
    for (let r = 0; r < 3; r++) {
      const avg = acc[r].map((s, i) => n[i] ? s / n[i] : 0), mx = Math.max(...avg) || 1, md = median(avg);
      if (mx < md * 1.6 + 0.3) continue;                    // nothing stands out: no idea
      const thr = r === 0 ? 0.42 : 0.5;
      for (let s = 0; s < nS; s++) { const q = (avg[s] - md) / (mx - md + 1e-9); if (q > thr) v[rows[r]][s] = q > 0.85 ? 3 : 2; else if (r === 2 && q > 0.3) v[rows[r]][s] = 1; }
    }
  }
  const hasK = v[0].some(x => x), hasS = v[1].some(x => x), hasH = v[4].some(x => x);
  return { v, spb, beats: M, tapping, hasK, hasS, hasH, hits: pk.length };
}

// the whole beat analysis of a recording
function analyzeBeat(x, sr, opts = {}) {
  const on = onsets(x, sr);
  let t = tempoOf(on, opts.lo || 70, opts.hi || 180, opts.prefer || 0);
  if (!t.bpm) return { ok: false, why: 'TOO SHORT' };
  const tapping = isTapping(on);
  if (tapping && !opts.prefer) t = tapTempo(on, t, opts.lo || 70, opts.hi || 180);
  const [a0, a1] = activeSpan(on);
  if (a1 - a0 < on.fps * 2) return { ok: false, why: 'TOO QUIET' };
  let beats = beatTrack(on, t.bpm);
  const bar = barOf(on, beats, opts.meter || 0, tapping);
  if (tapping) {
    // finger drumming: the bar starts where the tapping started
    const f0 = strongPeaks(on).find(f => f >= a0) ?? a0;
    let bi = 0; for (let i = 0; i < beats.length; i++) if (Math.abs(beats[i] - f0) < Math.abs(beats[bi] - f0)) bi = i;
    bar.down = bi % bar.meter;
  }
  // the tempo from the beats it found (better than the autocorrelation alone)
  const inner = beats.filter(b => b >= a0 && b <= a1);
  let bpm = t.bpm;
  if (inner.length > 4) { const per = (inner[inner.length - 1] - inner[0]) / (inner.length - 1); const b2 = on.fps * 60 / per; if (Math.abs(Math.log2(b2 / t.bpm)) < 0.05) bpm = b2; }
  let spb = bar.swing8 > 0.75 && bar.meter === 4 ? 3 : 4;
  if (tapping) {
    // which grid the hits sit on: 16ths or triplets
    const pk = strongPeaks(on), fit = k => pk.reduce((s, f) => { let i = 0; while (i + 1 < beats.length && beats[i + 1] <= f) i++; const a = beats[i], z = beats[i + 1] ?? a + (beats[1] - beats[0]); const st = (f - a) / (z - a) * k; return s + Math.abs(st - Math.round(st)); }, 0) / Math.max(1, pk.length);
    spb = fit(3) < fit(4) * 0.6 ? 3 : 4;
  }
  const pat = drumPattern(on, beats, bar, spb);
  // where the first "one" was, in seconds (for lining the loop up with what was heard)
  let firstOne = beats.findIndex((b, i) => b >= a0 - 3 && ((i - bar.down) % bar.meter + bar.meter) % bar.meter === 0);
  return { ok: true, bpm, conf: t.conf, ...bar, spb, pattern: pat, beatTimes: beats.map(b => frameTime(on, b)), firstOne: firstOne >= 0 ? frameTime(on, beats[firstOne]) : 0, on };
}

// ----------------------------------------------------------------------------------------------- pitch (YIN, by FFT)
function pitchTrack(x, sr, kind) {
  const f = kind === 'bass' ? 4 : 2, y = decimate(x, f, kind === 'bass' ? 320 : 0, sr), sr2 = sr / f;
  const W = 1024, H = W / 2, hop = Math.round(sr2 / 100), fmin = kind === 'bass' ? 32 : 70, fmax = kind === 'bass' ? 420 : 1600;
  const tmin = Math.floor(sr2 / fmax), tmax = Math.min(H - 2, Math.ceil(sr2 / fmin));
  const nF = Math.max(0, Math.floor((y.length - W) / hop));
  const f0 = new Float32Array(nF), ap = new Float32Array(nF).fill(1), rms = new Float32Array(nF);
  const re = new Float32Array(W), im = new Float32Array(W), cr = new Float32Array(W), ci = new Float32Array(W);
  const sq = new Float64Array(y.length + 1); for (let i = 0; i < y.length; i++) sq[i + 1] = sq[i] + y[i] * y[i];
  const d = new Float32Array(H);
  for (let fr = 0; fr < nF; fr++) {
    const s0 = fr * hop;
    rms[fr] = Math.sqrt((sq[s0 + W] - sq[s0]) / W);
    if (rms[fr] < 1e-4) continue;
    for (let i = 0; i < W; i++) { re[i] = i < H ? y[s0 + i] : 0; im[i] = y[s0 + i]; }
    fft(re, im);
    // a = the first half (real part in), b = the whole frame (imaginary part in); c = conj(A) * B
    for (let k = 0; k < W; k++) {
      const k2 = (W - k) % W, zr = re[k], zi = im[k], wr = re[k2], wi = -im[k2];
      const ar = (zr + wr) / 2, ai = (zi + wi) / 2, br = (zi - wi) / 2, bi = -(zr - wr) / 2;
      cr[k] = ar * br + ai * bi; ci[k] = ar * bi - ai * br;
    }
    fft(cr, ci, true);
    const e1 = sq[s0 + H] - sq[s0];
    let run = 0; d[0] = 1;
    for (let t = 1; t < H; t++) { const e2 = sq[s0 + t + H] - sq[s0 + t]; const dt = Math.max(0, e1 + e2 - 2 * cr[t]); run += dt; d[t] = run > 0 ? dt * t / run : 1; }
    let tau = -1;
    for (let t = tmin; t <= tmax; t++) if (d[t] < 0.15) { while (t + 1 <= tmax && d[t + 1] < d[t]) t++; tau = t; break; }
    if (tau < 0) { let m = 1e9; for (let t = tmin; t <= tmax; t++) if (d[t] < m) { m = d[t]; tau = t; } }
    if (tau <= tmin || tau >= tmax) continue;
    const a = d[tau - 1], b = d[tau], c = d[tau + 1], den = a - 2 * b + c;
    const tt = tau + (den > 0 ? 0.5 * (a - c) / den : 0);
    f0[fr] = sr2 / tt; ap[fr] = b;
  }
  return { fps: sr2 / hop, t0: W / 2 / sr2, f0, ap, rms, n: nF };
}
// notes: steady stretches of pitch; a new one where the pitch moves or the sound starts again
function notesOf(tr, kind) {
  const n = tr.n, out = []; if (!n) return out;
  const gate = Math.max(pct(tr.rms, 0.9) * (kind === 'bass' ? 0.12 : 0.08), 3e-4);
  const voiced = i => tr.f0[i] > 0 && tr.ap[i] < (kind === 'bass' ? 0.3 : 0.25) && tr.rms[i] > gate;
  const m = new Float32Array(n); for (let i = 0; i < n; i++) m[i] = voiced(i) ? 69 + 12 * Math.log2(tr.f0[i] / 440) : NaN;
  // a 5-frame median against octave slips
  const ms = Float32Array.from(m, (v, i) => { if (isNaN(v)) return NaN; const w = []; for (let k = -2; k <= 2; k++) if (!isNaN(m[i + k])) w.push(m[i + k]); return median(w); });
  let cur = null, miss = 0, away = 0;
  const close = (e) => { if (cur && e - cur.a >= 6) { const p = ms.slice(cur.a, e).filter(v => !isNaN(v)); out.push({ t0: cur.a / tr.fps + tr.t0, t1: e / tr.fps + tr.t0, m: median(p), e: cur.e / Math.max(1, e - cur.a) }); } cur = null; };
  for (let i = 0; i < n; i++) {
    const v = ms[i];
    if (isNaN(v)) { if (cur && ++miss >= 4) close(i - miss + 1); continue; }
    miss = 0;
    if (!cur) { cur = { a: i, ref: v, e: tr.rms[i] }; away = 0; continue; }
    const re = tr.rms[i] > 2.2 * Math.min(tr.rms[i - 3] || 1, tr.rms[i - 4] || 1, tr.rms[i - 5] || 1) && i - cur.a > 8;   // played again
    if (Math.abs(v - cur.ref) > 0.8) away++; else { away = 0; if (i - cur.a < 6) cur.ref = (cur.ref + v) / 2; }
    if (away >= 3 || re) { close(re ? i : i - away + 1); cur = { a: re ? i : i - 2, ref: v, e: 0 }; away = 0; }
    cur.e += tr.rms[i];
  }
  close(n);
  return out;
}
// what the sound is like (for AUTO bass sound): bright (overtones) and how fast notes fade
function timbreOf(x, sr, notes) {
  if (!notes.length) return { bright: 0.3, decay: 0.5 };
  let lo = 0, hi = 0, dec = 0, nd = 0;
  const N = 4096, re = new Float32Array(N), im = new Float32Array(N), w = hann(N);
  for (const nt of notes.slice(0, 24)) {
    const s = Math.floor(nt.t0 * sr); if (s + N > x.length) continue;
    for (let i = 0; i < N; i++) { re[i] = x[s + i] * w[i]; im[i] = 0; } fft(re, im);
    const f1 = mtof(nt.m), bin = sr / N;
    for (let k = 1; k < N / 2; k++) { const f = k * bin, p = re[k] * re[k] + im[k] * im[k]; if (f < f1 * 1.5) lo += p; else if (f < f1 * 8) hi += p; }
    const e = i => { let q = 0; const a = Math.floor(i * sr); for (let j = a; j < Math.min(x.length, a + 1024); j++) q += x[j] * x[j]; return q; };
    const len = nt.t1 - nt.t0; if (len > 0.15) { dec += clamp(e(nt.t0 + len * 0.8) / (e(nt.t0 + 0.02) + 1e-12), 0, 1); nd++; }
  }
  return { bright: hi / (lo + hi + 1e-12), decay: nd ? 1 - dec / nd : 0.5 };
}

// ----------------------------------------------------------------------------------------------- chroma, key, chords
// 12 notes per segment [t0, t1) (seconds) from a 4096-point spectrum at half the rate; also the low notes (bass)
function chromaSegs(x, sr, segs) {
  const y = decimate(x, 2, 0, sr), sr2 = sr / 2, N = 4096, hop = 1024, bin = sr2 / N, w = hann(N);
  const re = new Float32Array(N), im = new Float32Array(N);
  const map = []; for (let k = Math.ceil(55 / bin); k <= Math.floor(2100 / bin); k++) { const p = 12 * Math.log2(k * bin / 440) + 69, r = Math.round(p); map.push([k, mod12(r), Math.max(0, 1 - Math.abs(p - r) * 2), k * bin < 220]); }
  const frames = [];
  for (let s = 0; s + N <= y.length; s += hop) {
    for (let i = 0; i < N; i++) { re[i] = y[s + i] * w[i]; im[i] = 0; } fft(re, im);
    const c = new Float32Array(12), b = new Float32Array(12); let e = 0;
    for (const [k, pc, wt, low] of map) { const m = Math.sqrt(re[k] * re[k] + im[k] * im[k]) * wt; c[pc] += m; if (low) b[pc] += m; e += m; }
    frames.push({ t: (s + N / 2) / sr2, c, b, e });
  }
  const emax = Math.max(1e-9, ...frames.map(f => f.e));
  return segs.map(([a, z]) => {
    const c = new Float32Array(12), b = new Float32Array(12); let n = 0;
    for (const f of frames) if (f.t >= a && f.t < z && f.e > emax * 0.02) { for (let j = 0; j < 12; j++) { c[j] += Math.log1p(20 * f.c[j] / f.e); b[j] += f.b[j] / f.e; } n++; }
    return n ? { c, b, n } : null;
  });
}
const KK = { maj: [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88], min: [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17] };
function keyOf(ch) {
  let best = null, bs = -2;
  const mean = a => a.reduce((s, v) => s + v, 0) / a.length;
  const cm = mean(ch);
  for (const mode of ['maj', 'min']) for (let r = 0; r < 12; r++) {
    const p = KK[mode], pm = mean(p); let num = 0, da = 0, db = 0;
    for (let i = 0; i < 12; i++) { const a = ch[(i + r) % 12] - cm, b = p[i] - pm; num += a * b; da += a * a; db += b * b; }
    const s = num / Math.sqrt(da * db + 1e-12);
    if (s > bs) { bs = s; best = { root: r, mode }; }
  }
  return { ...best, score: bs };
}
// one chord per segment: how well the notes fit each chord of the key, and how chords like to follow each other
function chordsOf(segs, key, stay = 0.2) {
  const cands = [0, 1, 2, 3, 4, 5, 6].map(d => ({ d, q: null }));
  if (key.mode === 'min') cands.push({ d: 4, q: 'min' });          // v as well as V
  const tmpl = c => { const t = new Float32Array(12), pcs = chordPcs(key, c); pcs.forEach((pc, i) => t[pc] = i === 0 ? 1 : i === 1 ? 0.8 : 0.85); return t; };
  const T = cands.map(tmpl);
  const em = segs.map(s => cands.map((c, i) => {
    if (!s) return 0;
    let ab = 0, aa = 0, bb = 0; for (let j = 0; j < 12; j++) { ab += s.c[j] * T[i][j]; aa += s.c[j] * s.c[j]; bb += T[i][j] * T[i][j]; }
    let v = ab / Math.sqrt(aa * bb + 1e-12);
    const bs = s.b.reduce((a, q) => a + q, 0); if (bs > 0) v += 0.25 * s.b[chordRoot(key, c)] / bs;   // the bass on the root
    return 9 * v;
  }));
  const tr = (a, b) => Math.log((a.d === b.d && a.q === b.q ? stay : (1 - stay) * TRANS[key.mode][a.d][b.d]) + 0.02);
  const n = segs.length, C = cands.length; if (!n) return [];
  let sc = em[0].map((e, i) => e + (cands[i].d === 0 ? 0.6 : 0)), bk = [];
  for (let t = 1; t < n; t++) {
    const ns = [], b = [];
    for (let j = 0; j < C; j++) { let best = -1e9, bi = 0; for (let i = 0; i < C; i++) { const v = sc[i] + tr(cands[i], cands[j]); if (v > best) { best = v; bi = i; } } ns.push(best + em[t][j]); b.push(bi); }
    sc = ns; bk.push(b);
  }
  let j = sc.indexOf(Math.max(...sc)); const path = [j];
  for (let t = n - 2; t >= 0; t--) { j = bk[t][j]; path.unshift(j); }
  return path.map(i => ({ ...cands[i] }));
}
// a chord name from 12 notes, any key (the live display while listening)
function chordGuess(c) {
  let best = '', bs = -1;
  for (let r = 0; r < 12; r++) for (const q of ['maj', 'min']) {
    const pcs = IV[q].map(i => (r + i) % 12); let ab = 0, aa = 0; for (let j = 0; j < 12; j++) aa += c[j] * c[j];
    pcs.forEach((p, i) => ab += c[p] * (i ? 0.85 : 1));
    const s = ab / Math.sqrt(aa * 2.4 + 1e-12); if (s > bs) { bs = s; best = NN[r] + QNAME[q]; }
  }
  return bs > 0.55 ? best : '';
}
