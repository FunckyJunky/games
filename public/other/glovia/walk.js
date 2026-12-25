// walk.js: a walk with a route, for Glovia. Only sums, so node can test it (tools/glovia/walk.test.mjs); app.js does the talking.
(root => {
  const R = Math.PI / 180, dist = (a, b) => Math.hypot((b[1] - a[1]) * R * Math.cos((a[0] + b[0]) / 2 * R), (b[0] - a[0]) * R) * 6371e3, bear = (a, b) => (Math.atan2((b[1] - a[1]) * Math.cos(a[0] * R), b[0] - a[0]) / R + 360) % 360;
  const KIND = { history: /histor|fort|kasteel|monument|eeuw|centur|oorlog|\bwar\b|museum|marine|navy|gebouwd|built|kerk|church|toren|tower|вік|війн|церк/i, nature: /natuur|nature|park|bos|duin|dune|forest|vogel|bird|polder|wad|garden|tuin|парк|ліс/i, sea: /zee|\bsea\b|haven|harbou?r|dijk|dike|strand|beach|vuurtoren|lighthouse|schip|ship|море|порт/i };
  // two things of 120 m or more apart, in the order that makes a round of about the right length
  function pick(items, at, min, kind = '', told = []) {
    const want = Math.max(10, Math.min(120, min)) * 72, c = [], re = KIND[kind]; for (const x of items) { const p = [x.la, x.lo], d = dist(at, p); if (d < 130 || d * 2.4 > want * 1.35 || c.some(y => dist([y.la, y.lo], p) < 140)) continue; c.push(x); if (c.length > 15) break; }
    let best = null; const go = L => { let m = 0, p = at; for (const x of L) { m += dist(p, [x.la, x.lo]); p = [x.la, x.lo]; } m = (m + dist(p, at)) * 1.3; const off = Math.abs(m - want) / want; if (m < want * 1.3) { const s = off * 2 - .22 * Math.min(3, L.length) + L.reduce((q, x) => q + (told.includes(x.t) ? .2 : 0) - (re && re.test(`${x.t} ${x.d} ${x.x}`) ? .35 : 0), 0) / L.length; if (!best || s < best.s) best = { s, L: [...L], m: Math.round(m) }; } if (L.length < 3) for (const x of c) if (!L.includes(x)) go([...L, x]); };
    for (const x of c) go([x]); return best && { stops: best.L, m: best.m };
  }
  // where on the way they are: off = metres beside it, left = metres still to go, i = the piece
  function along(w, at, from = 0) {
    const k = Math.cos(at[0] * R), X = p => [(p[1] - at[1]) * R * k * 6371e3, (p[0] - at[0]) * R * 6371e3]; let best = { off: 1e9, i: 0, u: 0 };
    for (let i = Math.max(0, from); i < w.length - 1; i++) { const a = X(w[i]), b = X(w[i + 1]), dx = b[0] - a[0], dy = b[1] - a[1], l = dx * dx + dy * dy, u = l ? Math.max(0, Math.min(1, -(a[0] * dx + a[1] * dy) / l)) : 0, off = Math.hypot(a[0] + u * dx, a[1] + u * dy); if (off < best.off - .01) best = { off, i, u }; }
    let left = 0; for (let i = best.i; i < w.length - 1; i++) left += dist(w[i], w[i + 1]) * (i == best.i ? 1 - best.u : 1); return { off: Math.round(best.off), left: Math.round(left), i: best.i, u: best.u };
  }
  // left, right or on, from the shape of the way 12 m before and after a point
  function turnAt(w, i) { const walk = (d, s) => { let p = i, m = 0; while (p + s >= 0 && p + s < w.length && m < d) { m += dist(w[p], w[p + s]); p += s; } return w[p]; }; if (i <= 0 || i >= w.length - 1) return 'on'; const a = bear(walk(12, -1), w[i]), b = bear(w[i], walk(12, 1)), t = ((b - a + 540) % 360) - 180; return Math.abs(t) < 28 ? 'on' : (Math.abs(t) < 55 ? 'slightly ' : Math.abs(t) > 150 ? 'sharp ' : '') + (t > 0 ? 'right' : 'left'); }
  const turns = g => g.st.map(s => ({ ...s, d: turnAt(g.w, s.i) })).filter((s, i) => i && (s.d != 'on' || s.n));
  function next(g, a) { let m = 0, p = a.i; const t = turns(g).find(s => s.i > a.i); if (!t) return null; for (let i = a.i; i < t.i; i++) m += dist(g.w[i], g.w[i + 1]) * (i == a.i ? 1 - a.u : 1); return { ...t, away: Math.round(m) }; }
  const WIND = ['north', 'north-east', 'east', 'south-east', 'south', 'south-west', 'west', 'north-west'], compass = (a, b) => WIND[Math.round(bear(a, b) / 45) % 8], m10 = m => m > 950 ? `${(m / 1000).toFixed(1)} km` : `${Math.max(10, Math.round(m / 10) * 10)} m`;
  const say = t => t.d == 'on' ? `straight on into ${t.n}` : `${t.d}${t.n ? ` into ${t.n}` : ''}`;
  // the first directions of a leg in words
  function words(g, from = { i: 0, u: 0 }, n = 3) { const T = turns(g).filter(s => s.i > from.i).slice(0, n), here = [...g.st].reverse().find(s => s.i <= from.i); if (!g.st.length) return `about ${m10(dist(g.w[0], g.w.at(-1)))} in a straight line to the ${compass(g.w[0], g.w.at(-1))}. The streets are not known, so say only that`; const at = i => { let m = 0; for (let k = from.i; k < i; k++) m += dist(g.w[k], g.w[k + 1]) * (k == from.i ? 1 - from.u : 1); return m; }; let p = 0; return [`${here?.n ? `along ${here.n}, ` : ''}heading ${compass(g.w[from.i], g.w[Math.min(g.w.length - 1, from.i + 2)])}`, ...T.map(t => { const m = at(t.i), s = `after ${m10(m - p)} ${say(t)}`; p = m; return s; })].join(', then '); }
  const plain = (a, b) => ({ m: Math.round(dist(a, b) * 1.3), s: Math.round(dist(a, b) * 1.3 / 1.25), w: [a, b], st: [] });
  root.GloWalk = { pick, along, next, words, say, dist, turnAt, plain, m10 };
})(typeof window == 'undefined' ? globalThis : window);
