// hear.js: whose voice is it? The sums, without the page and without the model (that is `embed`), so they can be tested by themselves.
// Sound comes in as 16 kHz; a turn is what one person says until a pause. Nothing here keeps sound: only a row of 192 numbers per turn.
export const SR = 16000, FR = 320;
const dot = (a, b) => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * b[i]; return s; }, unit = a => { const n = Math.sqrt(dot(a, a)) || 1; return Array.from(a, x => x / n); };

/* the picture of the sound that the model reads: 80 bands, every 10 ms, as Kaldi makes it */
const N = 512, WIN = 400, HOP = 160, win = Float64Array.from({ length: WIN }, (_, i) => Math.pow(.5 - .5 * Math.cos(2 * Math.PI * i / (WIN - 1)), .85)), mel = f => 1127 * Math.log(1 + f / 700);
const BANDS = (() => { const lo = mel(20), d = (mel(8000) - lo) / 81; return Array.from({ length: 80 }, (_, b) => { const l = lo + b * d, c = l + d, r = c + d, w = []; let from = -1; for (let k = 0; k < N / 2; k++) { const m = mel(k * SR / N); if (m > l && m < r) { if (from < 0) from = k; w.push(m <= c ? (m - l) / d : (r - m) / d); } } return { from, w }; }); })();
const cosT = Float64Array.from({ length: N / 2 }, (_, i) => Math.cos(2 * Math.PI * i / N)), sinT = Float64Array.from({ length: N / 2 }, (_, i) => Math.sin(2 * Math.PI * i / N)), REV = Uint16Array.from({ length: N }, (_, i) => { let r = 0; for (let b = 0; b < 9; b++) r |= (i >> b & 1) << 8 - b; return r; });
export function fbank(x) {
  const T = Math.max(0, 1 + Math.floor((x.length - WIN) / HOP)), out = new Float32Array(T * 80), re = new Float64Array(N), im = new Float64Array(N), f = new Float64Array(WIN), EPS = 1.1920929e-7;
  for (let t = 0; t < T; t++) {
    let m = 0; for (let i = 0; i < WIN; i++) m += f[i] = x[t * HOP + i]; m /= WIN; for (let i = 0; i < WIN; i++) f[i] -= m; for (let i = WIN - 1; i > 0; i--) f[i] -= .97 * f[i - 1]; f[0] -= .97 * f[0];
    re.fill(0); im.fill(0); for (let i = 0; i < WIN; i++) re[REV[i]] = f[i] * win[i];
    for (let s = 1; s < N; s <<= 1) for (let k = 0, st = N / (2 * s); k < s; k++) { const c = cosT[k * st], q = -sinT[k * st]; for (let i = k; i < N; i += 2 * s) { const j = i + s, a = re[j] * c - im[j] * q, b = re[j] * q + im[j] * c; re[j] = re[i] - a; im[j] = im[i] - b; re[i] += a; im[i] += b; } }
    for (let b = 0; b < 80; b++) { const { from, w } = BANDS[b]; let e = 0; for (let k = 0; k < w.length; k++) { const j = from + k; e += w[k] * (re[j] * re[j] + im[j] * im[j]); } out[t * 80 + b] = Math.log(Math.max(EPS, e)); }
  }
  for (let b = 0; b < 80; b++) { let m = 0; for (let t = 0; t < T; t++) m += out[t * 80 + b]; m /= T; for (let t = 0; t < T; t++) out[t * 80 + b] -= m; }
  return { data: out, T };
}
/** any rate to 16 kHz, piece by piece */
export function resampler(rate) {
  const step = rate / SR, HALF = Math.ceil(12 * Math.max(1, step)), fc = Math.min(1, 1 / step) * .92; let buf = new Float32Array(HALF), pos = HALF;
  return x => { const a = new Float32Array(buf.length + x.length); a.set(buf); a.set(x, buf.length); const out = []; while (pos + HALF < a.length) { const i0 = Math.ceil(pos - HALF), i1 = Math.floor(pos + HALF); let s = 0; for (let i = i0; i <= i1; i++) { const d = i - pos, z = Math.PI * d * fc; s += a[i] * (Math.abs(z) < 1e-9 ? 1 : Math.sin(z) / z) * (.5 + .5 * Math.cos(Math.PI * d / (HALF + 1))) * fc; } out.push(s); pos += step; } const cut = Math.max(0, Math.floor(pos) - HALF - 1); buf = a.slice(cut); pos -= cut; return Float32Array.from(out); };
}

/** save = {me: [{v, n, s}], others: [{v, n, s}]}  me: their voice (more than one way of sounding is possible), others: only while it is not yet clear whose phone this is */
export function createHear({ embed, tell, save, keep }) {
  let P = save?.me ? save : { me: [], others: [] }, rest = new Float32Array(0), floor = .004, quiet = 0, on = false, busy = false, turn = null, last = null;
  const best = (v, L) => L.reduce((q, c) => { const s = dot(v, c.v); return s > q.s ? { s, c } : q; }, { s: -1, c: null }), known = () => P.me.length > 0;
  const state = () => { const c = P.others.reduce((a, x) => x.s > (a?.s || 0) ? x : a, null); return { known: known(), part: known() ? 1 : Math.min(.95, c ? Math.min(c.s / 40, c.n / 7) : 0) }; };
  const judge = (v, sec) => { if (!known()) return { who: '', s: 0 }; const { s } = best(v, P.me), [yes, no] = sec >= 2.2 ? [.52, .4] : sec >= 1.5 ? [.46, .3] : [.4, .16]; return { who: s >= yes ? 'me' : s < no ? 'other' : '', s }; };
  const mixIn = (c, v, sec) => { const k = Math.max(.03, Math.min(.5, sec / (c.s + sec))); c.v = unit(c.v.map((x, i) => x * (1 - k) + v[i] * k)); c.n++; c.s += sec; };
  function learn(v, sec) {
    sec = Math.min(sec, 6); if (sec < 1.8) return;   // a long story on the television counts no more than one sentence
    if (known()) { const { s, c } = best(v, P.me); if (s > .6 && sec >= 2.2) { mixIn(c, v, sec); keep(P); } return; }   // later on only from what is surely them
    const { s, c } = best(v, P.others); if (s > .52) mixIn(c, v, sec); else P.others.push({ v, n: 1, s: sec }); if (P.others.length > 8) P.others.sort((a, b) => b.s - a.s).pop();
    const [a, z] = [...P.others].sort((x, y) => y.s - x.s); if (a.n >= 7 && a.s >= 40 && (a.s > 2 * (z?.s || 0) || a.s > 100 && a.s > 1.4 * (z?.s || 0))) { P = { me: [a], others: [] }; tell({ t: 'known' }); }   // the one who talks most here: that is them. Other voices are forgotten
    keep(P); tell({ t: 'state', ...state() });
  }
  async function look(T, end) {
    busy = true; try { let n = 0; for (const f of T.f) n += f.length; const x = new Float32Array(n); let o = 0; for (const f of T.f) { x.set(f, o); o += f.length; } T.seen = n; const v = unit(await embed(fbank(x))), sec = n / SR; T.sum = T.sum ? T.sum.map((q, i) => q + v[i] * sec) : v.map(q => q * sec); T.secs += sec;
      // somebody else takes over in the middle, without a pause: then the newest piece counts, not the whole
      const now = judge(v, sec), all = judge(unit(T.sum), Math.min(T.secs, 6)), r = now.who && all.who && now.who != all.who ? now : all.who ? all : now; if (now.who && all.who && now.who != all.who) T.mixed = true; T.who = r.who; T.s = r.s;
      last = { v: unit(T.sum), sec: T.total / SR }; if (r.who) tell({ t: 'who', who: r.who, s: +r.s.toFixed(2), sec: +sec.toFixed(1) }); } catch (e) { tell({ t: 'err', e: String(e?.message || e) }); } busy = false; if (end) close(T);
  }
  const close = T => { if (T.sum && !T.mixed) learn(unit(T.sum), T.total / SR); tell({ t: 'end', who: T.who || '' }); };
  function finish() { const T = turn; turn = null; if (!T) return; T.over = true; if (T.total < SR * .9) return; const wait = () => busy ? setTimeout(wait, 40) : T.fresh > SR * .7 || !T.sum ? look(T, true) : close(T); wait(); }
  const api = {
    /** the microphone is theirs now (she listens), or not (she talks) */
    listen(v) { if (v == on) return; on = v; rest = new Float32Array(0); quiet = 0; if (!v) finish(); },
    push(x) {
      if (!on) return; const a = new Float32Array(rest.length + x.length); a.set(rest); a.set(x, rest.length); let i = 0;
      for (; i + FR <= a.length; i += FR) {
        const f = a.slice(i, i + FR); let e = 0; for (const q of f) e += q * q; e = Math.sqrt(e / FR); floor = e < floor ? floor * .9 + e * .1 : floor * 1.0008 + 1e-7; const voice = e > Math.max(.006, floor * 2.6);
        if (voice) { quiet = 0; turn ||= { f: [], sum: null, secs: 0, total: 0, fresh: 0, who: '', seen: 0 }; } else quiet++;
        if (turn && (voice || quiet < 6)) { turn.f.push(f); turn.total += FR; turn.fresh += FR; while (turn.f.length > 175) turn.f.shift(); }   // at most three and a half seconds at a time
        if (turn && quiet > 38) finish(); else if (turn && !busy && turn.fresh >= SR * (turn.sum ? 1.4 : 1.6)) { turn.fresh = 0; look(turn); }
      }
      rest = a.slice(i);
    },
    /** they put it right by saying it */
    mine() { if (!last) return false; if (known()) { const { s, c } = best(last.v, P.me); if (s > .45) mixIn(c, last.v, last.sec); else { P.me.push({ v: last.v, n: 1, s: last.sec }); if (P.me.length > 4) P.me.splice(1, 1); } } else P = { me: [{ v: last.v, n: 1, s: last.sec }], others: [] }; keep(P); tell({ t: 'state', ...state() }); return true; },
    forget() { P = { me: [], others: [] }; last = null; keep(P); tell({ t: 'state', ...state() }); }, state, get P() { return P; }
  };
  return api;
}
