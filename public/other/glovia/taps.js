// taps.js: feels taps on the phone, through cloth too, and a shake. m.glovia uses it in her silent pocket mode.
// A tap is one sharp spike that is gone at once; a step is a slow wave. So it looks at how suddenly the movement changes, against how restless things already are.
export function createTaps({ on, shake, felt }) {
  let k = 1, last = null, calm = .15, hits = [], pend = null, T = 0, swings = [], dir = null, deadT = -1e9, walk = 0, lp = null;
  const done = t => { if (hits.length && t - hits.at(-1) > 560) { const n = hits.length; hits = []; if (n <= 3) on(n, { walking: walk > 1.1 }); } };
  const api = {
    /** 0 = a light touch is enough, 1 = normal, 2 = only firm ones */
    firm(v) { k = [.62, 1, 1.7][v] ?? 1; }, get walking() { return walk > 1.1; },
    /** one measurement: time in ms, movement without gravity in m/s2 */
    push(t, x, y, z) {
      T = t; const a = [x, y, z]; if (!last) { last = a; return; } const m = Math.hypot(x, y, z), j = Math.hypot(x - last[0], y - last[1], z - last[2]); last = a; walk += (m - walk) * .02;
      // shaking: hard, to and fro, a few times in a second
      if (t >= deadT && m > 13 * Math.sqrt(k)) { if (!dir || x * dir[0] + y * dir[1] + z * dir[2] < -40) { dir = a; swings.push(t); } } swings = swings.filter(s => t - s < 1100); if (swings.length >= 5) { swings = []; dir = null; hits = []; pend = null; deadT = t + 1500; return shake(); }
      if (t < deadT) return;
      if (pend) { pend.n++; pend.after += j; if (t - pend.t > 95) { const p = pend; pend = null; if (p.after / p.n < p.j * .42 && swings.length < 2) { hits.push(p.t); felt?.(hits.length); } deadT = Math.max(deadT, p.t + 120); } else if (j > pend.j) { pend.j = j; pend.t = t; pend.after = 0; pend.n = 0; } }
      else if (j > Math.max(1.15 * k, calm * (walk > 1.1 ? 8 : 6))) pend = { t, j, n: 0, after: 0 };
      if (!pend) calm += (Math.min(j, calm * 4 + .1) - calm) * .03; done(t);
    },
    idle(t) { if (!pend) done(t); }
  };
  return api;
}
/** the phone's own feeling of movement. ask() must come from a touch: an iPhone wants a yes */
export function motion(o) {
  const t = createTaps(o); let on = false, iv = 0, g = null, seen = 0;
  const go = e => { const a = e.acceleration, q = e.accelerationIncludingGravity; let v; if (a && a.x != null) v = [a.x, a.y, a.z]; else if (q && q.x != null) { g = g ? g.map((c, i) => c * .9 + [q.x, q.y, q.z][i] * .1) : [q.x, q.y, q.z]; v = [q.x - g[0], q.y - g[1], q.z - g[2]]; } else return; seen = Date.now(); t.push(performance.now(), ...v); };
  return { taps: t, async ask() { const D = globalThis.DeviceMotionEvent; if (!D) return false; if (!D.requestPermission) return true; try { return await D.requestPermission() == 'granted'; } catch { return false; } }, start() { if (on) return; on = true; addEventListener('devicemotion', go); iv = setInterval(() => t.idle(performance.now()), 120); }, stop() { on = false; removeEventListener('devicemotion', go); clearInterval(iv); }, get alive() { return Date.now() - seen < 1500; } };
}
