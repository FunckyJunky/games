// glo_walk.js: the way on foot along a few points, for Glovia's walks (error.blue/other/glovia).
//   GET /api/glo/walk?p=la,lo;la,lo[;...up to 5]  -> {ok, legs: [{m: metres, s: seconds, w: [[la, lo], ...], st: [{n: street, m: metres, i: where in w it begins}]}]}
// From Transitous (see glo_bus.js for their rules), kept for a day. Only when a walk begins or somebody has left the route.
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)", arr = (a) => (Array.isArray(a) ? a : []), one = (x, n) => String(x ?? "").replace(/[\u0000-\u001f\u007f]+/g, " ").replace(/\s+/g, " ").trim().slice(0, n);
/** Google's encoded polyline, with the precision the answer gives */
export function decode(s, precision = 5) { const o = [], k = 10 ** precision; let i = 0, a = 0, b = 0; const n = () => { let r = 0, m = 1, c; do { c = s.charCodeAt(i++) - 63; r += (c & 31) * m; m *= 32; } while (c >= 32 && i < s.length); return r % 2 ? -(r + 1) / 2 : r / 2; }; while (i < s.length) { a += n(); b += n(); o.push([+(a / k).toFixed(6), +(b / k).toFixed(6)]); } return o; }
async function leg(env, a, b) {
  const q = new URLSearchParams({ fromPlace: a.join(","), toPlace: b.join(","), directModes: "WALK", transitModes: "", maxDirectTime: "3600", detailedLegs: "true", language: "nl" }), key = new Request("https://error.blue/api/glo/walk-cache?" + q), hit = await caches.default.match(key); if (hit) return hit.json();
  const r = await fetch((env.GLO_BUS_URL || "https://api.transitous.org") + "/api/v5/plan?" + q, { headers: { "user-agent": UA, accept: "application/json" }, signal: AbortSignal.timeout(12000) }); if (!r.ok) throw new Error("transitous " + r.status);
  const g = arr((arr((await r.json()).direct)[0] || {}).legs)[0]; if (!g) return null; const w = [], st = [];
  for (const s of arr(g.steps)) { const p = s.polyline && s.polyline.points ? decode(String(s.polyline.points), s.polyline.precision || 7) : [], n = one(s.streetName, 80); if (!p.length) continue; const last = st[st.length - 1], i = Math.max(0, w.length - 1); if (last && last.n === n) last.m += Math.round(s.distance || 0); else st.push({ n, m: Math.round(s.distance || 0), i }); w.push(...(w.length ? p.slice(1) : p)); }
  if (w.length < 2 && g.legGeometry && g.legGeometry.points) w.splice(0, w.length, ...decode(String(g.legGeometry.points), g.legGeometry.precision || 7)); if (w.length < 2) return null;
  const o = { m: Math.round(g.distance || 0), s: Math.round(g.duration || 0), w, st }; await caches.default.put(key, new Response(JSON.stringify(o), { headers: { "content-type": "application/json", "cache-control": "public, max-age=86400" } })); return o;
}
export async function walk(env, q, take) {
  const P = String(q.get("p") || "").split(";").map((x) => x.split(",").map(Number)); if (P.length < 2 || P.length > 5 || P.some((p) => p.length !== 2 || !(Math.abs(p[0]) <= 90 && Math.abs(p[1]) <= 180))) return { ok: false, error: "points" };
  if (!(await take("h", 60, 400))) return { ok: false, error: "enough" };
  const pt = (p) => p.map((x) => +x.toFixed(5)), legs = await Promise.all(P.slice(1).map((p, i) => leg(env, pt(P[i]), pt(p)))); return legs.every(Boolean) ? { ok: true, legs } : { ok: false, error: "none" };
}
