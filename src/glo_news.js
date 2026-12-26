// glo_news.js: the news for Glovia (error.blue/other/glovia): from their town, their country and the world. Headlines with a line or two, from the feeds
// that papers and broadcasters publish themselves, so she never has to make any up.
//   GET /api/glo/news?city=&cc=nl   -> {ok, at, local: [{t, x, s, d, u}], land: [...], world: [...]}   t: headline, x: what it says, s: who wrote it, d: when, u: link
//   GET /api/glo/news?q=words&cc=nl -> {ok, items}   news about one subject
// Kept a quarter of an hour in Cloudflare's cache, per town and per country; the papers never see who asks. GLO_NEWS_URL: a pretend one, for tests.
const UA = "Glovia/1.0 (https://error.blue)", one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n);
const LAND = { nl: ["nl", "https://feeds.nos.nl/nosnieuwsalgemeen", "NOS", "https://feeds.nos.nl/nosnieuwsbuitenland", "NOS"], gb: ["en", "https://feeds.bbci.co.uk/news/uk/rss.xml", "BBC"], ie: ["en", "https://www.rte.ie/feeds/rss/?index=/news/", "RTE"], de: ["de"], be: ["nl"], fr: ["fr"], es: ["es"], it: ["it"], pl: ["pl"], ua: ["uk", "https://www.pravda.com.ua/rss/view_news/", "Ukrainska Pravda"], us: ["en"] };
const WORLD = ["https://feeds.bbci.co.uk/news/world/rss.xml", "BBC"];
const plain = (x) => String(x || "").replace(/^\s*<!\[CDATA\[|\]\]>\s*$/g, "").replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/<[^>]*>/g, " ").replace(/&#(\d+);/g, (_, n) => (n < 65536 ? String.fromCharCode(n) : "")).replace(/&#x([0-9a-f]+);/gi, (_, n) => String.fromCharCode(parseInt(n, 16) & 65535)).replace(/&quot;/g, '"').replace(/&apos;/g, "'").replace(/&nbsp;/g, " ").replace(/&amp;/g, "&");
/** the items of an RSS feed */
export function items(xml, by, n = 12) {
  const out = []; for (const m of String(xml).matchAll(/<item[\s>]([\s\S]*?)<\/item>/g)) {
    const g = (k) => plain((new RegExp(`<${k}(?:\\s[^>]*)?>([\\s\\S]*?)</${k}>`, "i").exec(m[1]) || [])[1]); let t = one(g("title"), 200), s = one(g("source") || g("News:Source") || by, 60); const d = Date.parse(g("pubDate")) || 0;
    if (s && t.endsWith(" - " + s)) t = t.slice(0, -3 - s.length); let x = one(g("description"), 900); if (!x || x.startsWith(t.slice(0, 40))) x = ""; if (x.length > 260) { const c = x.slice(0, 260), i = c.lastIndexOf(". "); x = i > 90 ? c.slice(0, i + 1) : c.slice(0, c.lastIndexOf(" ")) + "..."; }
    if (t) out.push({ t, x, s, d, u: one(g("link"), 400) }); if (out.length >= n) break; }
  return out;
}
async function feed(env, u, by, n) { const r = await fetch(env.GLO_NEWS_URL ? env.GLO_NEWS_URL + "?u=" + encodeURIComponent(u) : u, { headers: { "user-agent": UA, accept: "application/rss+xml, application/xml, text/xml" }, signal: AbortSignal.timeout(7000) }); if (!r.ok) throw new Error("feed " + r.status); const l = items(await r.text(), by, n); if (!l.length) throw new Error("feed empty"); return l; }
const first = async (...f) => { let e; for (const g of f) try { return await g(); } catch (x) { e = x; } console.log("glo news", String(e).slice(0, 100)); return null; };
const about = (env, q, cc, l, n) => first(() => feed(env, "https://www.bing.com/news/search?" + new URLSearchParams({ q, format: "rss", cc, setlang: l }), "", n));
const kept = async (key, s, make) => { const k = new Request("https://error.blue/api/glo/news-cache?" + new URLSearchParams({ key })), hit = await caches.default.match(k); if (hit) return hit.json(); const v = await make(); if (v) await caches.default.put(k, new Response(JSON.stringify(v), { headers: { "content-type": "application/json", "cache-control": `public, max-age=${s}` } })); return v || []; };
export async function theNews(env, p, take) {
  const cc = /^[a-z]{2}$/i.test(p.get("cc") || "") ? p.get("cc").toLowerCase() : "nl", [l, own, by, far, farBy] = LAND[cc] || ["en"], q = one(p.get("q"), 80).replace(/["\\]/g, ""), city = one(p.get("city"), 50).replace(/[^\p{L}\p{M}' .-]/gu, "");
  if (!(await take("n", 120, 1200))) return { ok: false, error: "enough" };
  if (q) return { ok: true, items: await kept(`q|${cc}|${q.toLowerCase()}`, 900, () => about(env, q, cc, l, 8)) };
  const NEWS = { nl: "nieuws", de: "Nachrichten", fr: "actualités", es: "noticias", it: "notizie", pl: "wiadomości", uk: "новини" }[l] || "news";
  const [local, land, world] = await Promise.all([
    city ? kept(`c|${cc}|${city.toLowerCase()}`, 1200, () => about(env, `"${city}"`, cc, l, 8)) : [],
    kept(`l|${cc}`, 900, () => first(...(own ? [() => feed(env, own, by, 10)] : []), () => feed(env, "https://www.bing.com/news/search?" + new URLSearchParams({ q: NEWS, format: "rss", cc, setlang: l }), "", 10))),
    kept(`w|${far ? cc : "all"}`, 900, () => first(...(far ? [() => feed(env, far, farBy, 8)] : []), () => feed(env, ...WORLD, 8)))]);
  const seen = new Set(), fresh = (a) => a.filter((x) => { if (x.d && Date.now() - x.d > 5 * 864e5) return false; const k = x.t.toLowerCase().slice(0, 50); if (seen.has(k)) return false; seen.add(k); return true; });
  return { ok: !!(local.length + land.length + world.length), at: Date.now(), local: fresh(local), land: fresh(land), world: fresh(world) };
}
