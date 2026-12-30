// Notes in S when each point of each project came (from) and went (until). items = the projects as they are at time t.
export function stamp(S, items, t) {
  for (const b of items) {
    const now = new Map(), walk = (h, w) => { const n = w ? w + "/" + h.naam : h.naam; for (const x of h.vast || []) now.set(n + "|" + x + "|v", [n, x, "v"]); for (const x of h.open || []) now.set(n + "|" + x + "|o", [n, x, "o"]); for (const o of h.onder || []) walk(o, n); };
    b.hoofdstukken.forEach((h) => walk(h, ""));
    const L = (S[b.id] ||= []), has = new Map(L.filter((r) => !r[4]).map((r) => [r[0] + "|" + r[1] + "|" + r[2], r]));
    for (const [k, r] of has) if (!now.has(k)) r[4] = t;
    for (const [k, r] of now) if (!has.has(k)) L.push([...r, t]);
  }
}
