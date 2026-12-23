// MICRO.OCO's guard: is somebody coming closer? Pure logic, no Cloudflare in it (tests: src/micro_guard.test.mjs).
// All places are fractions of the camera's own picture (0..1, y down), before any turning on a phone.
//
// The board says a few times a second which cells of a 40 x 30 grid move inside the area (esp32/XiaoMicro/motion.h).
// Along the arrow (from far to near) we follow the front of the moving patch, on a floor that's the feet. When the front goes
// steadily towards the arrow's head, somebody is coming, also when it's too dark for the AI to recognise a person.
export const GW = 40, GH = 30;
export const WHAT = ["closer", "person", "move"];

// the area until you draw your own: the owner's path (drawn on a screenshot, 23 Dec 2026), camera on its side
export const START = {
  poly: [[0.88, 0.511], [0.893, 0.636], [0.656, 0.605], [0.526, 0.61], [0.318, 0.636], [0.136, 0.661], [0, 0.684], [0, 0.248], [0.201, 0.275], [0.39, 0.346], [0.526, 0.429], [0.682, 0.468], [0.838, 0.487]],
  arrow: [[0.834, 0.545], [0.221, 0.545]],
};
export const DEFAULTS = { on: 0, what: "closer", sens: 1, quiet: 5, sure: 0, turn: 3, zone: START };

const clamp = (v) => Math.max(0, Math.min(1, Math.round(Number(v) * 1000) / 1000 || 0));
export function cleanZone(z) {
  if (!z || !Array.isArray(z.poly) || !Array.isArray(z.arrow) || z.poly.length < 3 || z.poly.length > 60 || z.arrow.length !== 2) return null;
  const pt = (p) => (Array.isArray(p) ? [clamp(p[0]), clamp(p[1])] : [0, 0]);
  const o = { poly: z.poly.map(pt), arrow: z.arrow.map(pt) }, [a, b] = o.arrow;
  let area = 0;
  o.poly.forEach((p, i) => { const q = o.poly[(i + 1) % o.poly.length]; area += p[0] * q[1] - q[0] * p[1]; });
  return Math.abs(area) / 2 < .004 || Math.hypot(a[0] - b[0], a[1] - b[1]) < .08 ? null : o;
}
function inside(poly, x, y) {
  let c = false;
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
    const [xi, yi] = poly[i], [xj, yj] = poly[j];
    if (yi > y !== yj > y && x < ((xj - xi) * (y - yi)) / (yj - yi) + xi) c = !c;
  }
  return c;
}
// the cells of the area, as 300 hex digits for the board
export function maskOf(zone) {
  let s = "";
  for (let i = 0; i < GW * GH; i += 4) {
    let v = 0;
    for (let k = 0; k < 4; k++) {
      const x = (i + k) % GW, y = Math.floor((i + k) / GW);
      let m = !zone;
      for (const [dx, dy] of [[.5, .5], [0, .5], [1, .5], [.5, 0], [.5, 1]]) m = m || inside(zone.poly, (x + dx) / GW, (y + dy) / GH);
      v = v << 1 | (m ? 1 : 0);
    }
    s += v.toString(16);
  }
  return s;
}
export function cellsOf(hex) {
  const out = [];
  for (let i = 0; i < hex.length && i < GW * GH / 4; i++) { const v = parseInt(hex[i], 16) || 0; for (let k = 0; k < 4; k++) if (v >> (3 - k) & 1) out.push(i * 4 + k); }
  return out;
}
// the biggest patch (cells up to 2 apart belong together)
function patch(cells) {
  const left = new Set(cells); let best = [];
  while (left.size) {
    const [f] = left, p = [f]; left.delete(f);
    for (let i = 0; i < p.length; i++) {
      const x = p[i] % GW, y = Math.floor(p[i] / GW);
      for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) {
        const n = (y + dy) * GW + x + dx;
        if (x + dx >= 0 && x + dx < GW && left.delete(n)) p.push(n);
      }
    }
    if (p.length > best.length) best = p;
  }
  return best;
}
const NEED = [7, 4, 3];
// how far along the arrow: 0 at its start, 1 at its head
export function along(zone, x, y) {
  const [a, b] = zone.arrow, dx = b[0] - a[0], dy = b[1] - a[1];
  return ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy);
}

export class Track {
  constructor() { this.clear(); }
  clear() { this.s = []; this.start = 0; }
  // one look: -> {n: looks in this track, front, closer, close}
  add(hex, zone, sens, now) {
    const p = patch(cellsOf(hex)), last = this.s[this.s.length - 1];
    if (last && now - last.t > 4000) this.clear();
    if (p.length < NEED[sens]) return this.sum();
    const f = p.map((c) => along(zone, (c % GW + .5) / GW, (Math.floor(c / GW) + .5) / GH)).sort((a, b) => a - b);
    if (!this.s.length) this.start = now;
    this.s.push({ t: now, f: f[Math.min(f.length - 1, Math.floor(f.length * .9))], n: p.length });
    if (this.s.length > 60) this.s.shift();
    return this.sum();
  }
  sum() {
    const s = this.s, n = s.length;
    if (!n) return { n: 0, front: 0, closer: false, close: false };
    const now = s[n - 1].t, r = s.filter((p) => now - p.t < 9000), mt = r.reduce((a, p) => a + p.t, 0) / r.length, mf = r.reduce((a, p) => a + p.f, 0) / r.length;
    let tf = 0, tt = 0, ff = 0;
    for (const p of r) { const a = p.t - mt, b = p.f - mf; tf += a * b; tt += a * a; ff += b * b; }
    const steady = tt && ff ? tf / Math.sqrt(tt * ff) : 0, gone = tt ? tf / tt * (now - r[0].t) : 0;     // how straight, how far
    return { n, front: s[n - 1].f, closer: r.length >= 4 && now - r[0].t >= 900 && gone >= .2 && steady >= .7, close: s[n - 1].f > .8 };
  }
}

// a box the AI found in the upright picture, back in the camera's own picture
export function unturn([x0, y0, x1, y1], turn) {
  const p = (X, Y) => (turn === 1 ? [Y, 1 - X] : turn === 2 ? [1 - X, 1 - Y] : turn === 3 ? [1 - Y, X] : [X, Y]);
  const a = p(x0, y0), b = p(x1, y1);
  return [Math.min(a[0], b[0]), Math.min(a[1], b[1]), Math.max(a[0], b[0]), Math.max(a[1], b[1])].map(clamp);
}
// width and height from a JPEG's header
export function jpegSize(u) {
  for (let i = 2; i + 9 < u.length && u[i] === 0xff;) {
    const m = u[i + 1];
    if (m >= 0xc0 && m <= 0xc3) return { w: u[i + 7] << 8 | u[i + 8], h: u[i + 5] << 8 | u[i + 6] };
    i += 2 + (u[i + 2] << 8 | u[i + 3]);
  }
  return null;
}
const ANIMALS = new Set(["cat", "dog", "bird", "horse", "sheep", "cow"]);
// what the AI's list says: things to draw, is there a person, or only an animal?
export function readSeen(list, size, turn) {
  const items = [];
  for (const o of Array.isArray(list) ? list : []) {
    if (!o || !o.box || !(o.score >= .5)) continue;
    const b = [o.box.xmin / size.w, o.box.ymin / size.h, o.box.xmax / size.w, o.box.ymax / size.h];
    if (b.every(Number.isFinite)) items.push({ l: String(o.label || "").toLowerCase().slice(0, 24), s: Math.round(o.score * 100), b: unturn(b, turn) });
  }
  items.sort((a, b) => b.s - a.s);
  const person = items.some((i) => i.l === "person" && i.s >= 60), pet = items.find((i) => ANIMALS.has(i.l) && i.s >= 70);
  return { items: items.slice(0, 12), person, animal: !person && pet ? pet.l : "" };
}
// is the person in the area? The feet count, or the middle
export function inZone(zone, items, turn) {
  return items.some((i) => {
    if (i.l !== "person" || i.s < 60) return false;
    const [x0, y0, x1, y1] = i.b, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
    const feet = turn === 1 ? [x1, cy] : turn === 2 ? [cx, y0] : turn === 3 ? [x0, cy] : [cx, y1];
    const near = [feet[0] * .92 + cx * .08, feet[1] * .92 + cy * .08];
    return inside(zone.poly, ...near) || inside(zone.poly, cx, cy);
  });
}
// tell the phone? -> "" or the reason
export function decide(g, tr, seen) {
  if (seen && seen.animal && g.what !== "move") return "";
  const person = !!(seen && seen.person);
  if (g.what === "move") return tr.n >= 3 ? (tr.closer ? "closer" : person ? "person" : seen && seen.animal ? "animal" : "move") : "";
  if (g.what === "person") return person ? (tr.closer ? "closer" : "person") : !seen && tr.closer ? "closer" : "";   // (no AI: better this than nothing)
  if (g.sure && !person) return "";
  return tr.closer || (person && tr.close && tr.n >= 4) ? "closer" : "";
}
