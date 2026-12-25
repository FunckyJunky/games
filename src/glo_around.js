// glo_around.js: what is around them, for Glovia (error.blue/other/glovia): real facts, so she never has to make one up.
//   GET /api/glo/around?la=&lo=  -> {ok, items: [{t: title, d: what it is, m: metres away, x: the first sentences, la, lo, w: "nl"}]}, nearest first
// From Wikipedia (text CC BY-SA 4.0, named in Settings > More): in the language of the country they are in, and in English. This server asks,
// with the place rounded to about 100 m, so Wikipedia never sees who asks. Kept for a day. GLO_WIKI_URL: a pretend one, for tests.
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)", one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), arr = (a) => (Array.isArray(a) ? a : []);
const metres = (a, b, c, d) => { const k = Math.PI / 180, x = (d - b) * k * Math.cos(((a + c) / 2) * k), y = (c - a) * k; return Math.round(Math.hypot(x, y) * 6371e3); };
const tongue = (la, lo) => (la > 50.7 && la < 53.7 && lo > 3.2 && lo < 7.3 ? "nl" : la > 44 && la < 52.5 && lo > 22 && lo < 40.3 ? "uk" : "");
// whole words up to n letters, ending with a sentence where that works
const cut = (x, n) => { x = one(x, 1200); if (x.length <= n) return x; const s = x.slice(0, n), i = s.lastIndexOf(". "); return i > n / 3 ? s.slice(0, i + 1) : s.slice(0, s.lastIndexOf(" ")) + "..."; };

async function wiki(env, w, la, lo) {
  const u = (env.GLO_WIKI_URL || `https://${w}.wikipedia.org`) + "/w/api.php?" + new URLSearchParams({ action: "query", format: "json", formatversion: "2", generator: "geosearch", ggscoord: `${la}|${lo}`, ggsradius: "1000", ggslimit: "14", prop: "extracts|coordinates|description", exintro: "1", explaintext: "1", exsentences: "5", exlimit: "14", colimit: "14", ...(env.GLO_WIKI_URL ? { lang: w } : {}) });
  const r = await fetch(u, { headers: { "user-agent": UA, accept: "application/json" }, signal: AbortSignal.timeout(8000) }); if (!r.ok) throw new Error("wikipedia " + r.status);
  return arr(((await r.json()).query || {}).pages).filter((p) => p.coordinates && p.coordinates[0] && one(p.extract, 60).length > 40).map((p) => ({ t: one(p.title, 100), d: one(p.description, 100), x: cut(p.extract, 520), la: +p.coordinates[0].lat, lo: +p.coordinates[0].lon, w }));
}
export async function around(env, la, lo, take) {
  const a = +la.toFixed(3), o = +lo.toFixed(3), key = new Request(`https://error.blue/api/glo/around-cache?la=${a}&lo=${o}`), hit = await caches.default.match(key); let l;
  if (hit) l = await hit.json();
  else {
    if (!(await take("w", 80, 800))) return { ok: false, error: "enough" };
    const got = await Promise.allSettled([tongue(a, o), "en"].filter(Boolean).map((w) => wiki(env, w, a, o))); if (got.every((g) => g.status == "rejected")) return { ok: false, error: "busy" };
    l = got.flatMap((g) => g.value || []); await caches.default.put(key, new Response(JSON.stringify(l), { headers: { "content-type": "application/json", "cache-control": "public, max-age=86400" } }));
  }
  // the same thing in two languages is one thing: the longer text stays
  const out = []; for (const p of l.map((p) => ({ ...p, m: metres(la, lo, p.la, p.lo) })).sort((x, y) => y.x.length - x.x.length)) if (!out.some((q) => q.w != p.w && metres(p.la, p.lo, q.la, q.lo) < 25)) out.push(p);
  return { ok: true, items: out.sort((x, y) => x.m - y.m).slice(0, 14) };
}
