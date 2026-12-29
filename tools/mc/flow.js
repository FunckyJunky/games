// flow.js: puts a spoken line on the beat. Pure functions, no browser needed.
// lineWarp: which moment of the recording must sound at which moment. stretch: does it without changing the pitch (WSOLA).
const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
// words: start times in s, dur: length in s, beat: length of a beat in s. The first word lands on 0, the last word (the rhyme) on a beat
// or an eighth, and words in between on the beats they are close to. Gives [[in, out], ...] with out counted from the slot.
function lineWarp(words, dur, beat) {
  const w0 = words[0] || 0, last = words[words.length - 1] - w0, pts = [[w0, 0]];
  if (last > beat * .35) {
    let best = null;
    for (const g of [beat, beat / 2]) {
      const k = Math.max(1, Math.round(last / g)), r = k * g / last;
      if (r >= .8 && r <= 1.25) { best = { end: k * g, r }; break; }
      if (!best || Math.abs(Math.log(r)) < Math.abs(Math.log(best.r))) best = { end: k * g, r };
    }
    const r = clamp(best.r, .75, 1.35), end = last * r;
    for (let k = 1; k * beat < end - beat * .4; k++) {
      let c = null;
      for (const w of words) { const t = w - w0, d = Math.abs(t * r - k * beat); if (t > 0 && t < last && (!c || d < c.d)) c = { t, d }; }
      const p = pts[pts.length - 1];
      if (!c || c.t + w0 <= p[0] + .05) continue;
      const a = (k * beat - p[1]) / (c.t + w0 - p[0]), b = (end - k * beat) / (last - c.t);
      if (a >= .7 && a <= 1.45 && b >= .7 && b <= 1.45) pts.push([c.t + w0, k * beat]);
    }
    pts.push([w0 + last, end]);
  }
  const p = pts[pts.length - 1]; pts.push([Math.max(dur, p[0] + .05), p[1] + Math.max(dur - p[0], .05)]);
  return pts;
}
const mapTo = (pts, x) => { let i = 1; while (i < pts.length - 1 && x > pts[i][0]) i++; const [a, b] = [pts[i - 1], pts[i]]; return b[1] + (x - b[0]) * (b[1] - a[1]) / (b[0] - a[0]); };
const mapFrom = (pts, y) => { let i = 1; while (i < pts.length - 1 && y > pts[i][1]) i++; const [a, b] = [pts[i - 1], pts[i]]; return b[0] + (y - b[1]) * (b[0] - a[0]) / (b[1] - a[1]); };
function stretch(x, sr, pts) {
  const H = Math.round(sr * .011), N = H * 2, S = Math.round(sr * .007), len = Math.ceil(pts[pts.length - 1][1] * sr), out = new Float32Array(len + N), win = new Float32Array(N);
  for (let i = 0; i < N; i++) win[i] = .5 - .5 * Math.cos(2 * Math.PI * i / N);
  let prev = null;
  for (let o = -H; o < len; o += H) {
    const want = Math.round(mapFrom(pts, (o + H) / sr) * sr) - H; let at = want;
    if (prev !== null) {
      const nat = prev + H; let best = -1e9;
      if (Math.abs(nat - want) <= 2) at = nat;
      else for (let d = -S; d <= S; d += 3) {
        let c = 0, e = 1e-6;
        for (let i = 0; i < N; i += 4) { const u = x[nat + i] || 0, v = x[want + d + i] || 0; c += u * v; e += v * v; }
        c /= Math.sqrt(e); if (c > best) { best = c; at = want + d; }
      }
    }
    for (let i = 0; i < N; i++) if (o + i >= 0) out[o + i] += (x[at + i] || 0) * win[i];
    prev = at;
  }
  return out.subarray(0, len);
}
// Which tempo and which moment is beat one, from taps in ms. known: tempos the app has read. The first tap is the one.
function fromTaps(t, known) {
  const n = t.length; if (n < 4) return null;
  const mx = (n - 1) / 2, my = t.reduce((a, b) => a + b, 0) / n; let a = 0, b = 0;
  t.forEach((y, i) => { a += (i - mx) * (y - my); b += (i - mx) ** 2; });
  let bpm = 60000 / (a / b), hit = null;
  for (const k of known) for (const m of [1, .5, 2]) { const d = Math.abs(Math.log(bpm / (k * m))); if (k && d < .08 && (!hit || d < hit.d)) hit = { d, v: k * m }; }
  if (hit) bpm = hit.v; const p = 60000 / bpm;
  return { bpm, one: my - mx * p, known: !!hit };
}
