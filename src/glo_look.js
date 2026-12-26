// glo_look.js: Glovia looks something up (error.blue/other/glovia), so she never has to make a fact up.
//   GET /api/glo/look?q=words&l=nl     -> {ok, items: [{t: title, d: what it is, x: the first sentences, w: "nl"}]}      a subject, a person, a word
//                                          ... and short: {t, x, s} | null, a quick answer from DuckDuckGo (a definition, a sum, a fact), s: where it is from
//   GET /api/glo/look?t=title&a=artist -> {ok, song: {t, d, x} | null, artist: {t, d, x} | null, facts: {y, al, g} | null}  a song. song only when the page is really about it
// Text from Wikipedia (CC BY-SA 4.0); year, album and kind of music from Apple's public iTunes Search, or else MusicBrainz (CC0). This server asks, so they never see who does. Kept a week. GLO_LOOK_URL: a pretend one, for tests.
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)", one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), arr = (a) => (Array.isArray(a) ? a : []);
const words = (s) => one(s, 300).toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/['’`]/g, "").replace(/[^\p{L}\p{N} ]+/gu, " ").split(" ").filter(Boolean), bare = (s) => words(s).join(" ");
const cut = (x, n) => { x = one(x, 4000); if (x.length <= n) return x; const s = x.slice(0, n), i = s.lastIndexOf(". "); return i > n / 3 ? s.slice(0, i + 1) : s.slice(0, s.lastIndexOf(" ")) + "..."; };
/** a title without what is only about the recording: (Remastered 2009), [Official Video], feat. somebody, - Live */
export const clean = (t) => one(one(t, 160).replace(/\s*[([][^)\]]*(remaster|official|video|audio|lyric|live|edit|version|mix|mono|stereo|feat|ft\.|hd|hq|bonus|demo)[^)\]]*[)\]]/gi, "").replace(/\s+-\s+(?:\d{4}\s+)?(remaster|live|radio edit|single|mono|stereo|edit|original)\b.*$/i, "").replace(/\s+(feat|ft)\.?\s.*$/i, ""), 120) || one(t, 120);
const get = async (env, u) => { const r = await fetch(env.GLO_LOOK_URL ? env.GLO_LOOK_URL + "?u=" + encodeURIComponent(u) : u, { headers: { "user-agent": UA, accept: "application/json" }, signal: AbortSignal.timeout(6000) }); if (!r.ok) throw new Error(new URL(u).host + " " + r.status); return r.json(); };
async function wiki(env, w, q, n, long) {
  const j = await get(env, `https://${w}.wikipedia.org/w/api.php?` + new URLSearchParams({ action: "query", format: "json", formatversion: "2", generator: "search", gsrsearch: q, gsrlimit: String(n), prop: "extracts|description|pageprops", ppprop: "disambiguation", exintro: "1", explaintext: "1", exlimit: String(n) }));
  return arr(j.query && j.query.pages).sort((a, b) => a.index - b.index).filter((p) => !(p.pageprops && "disambiguation" in p.pageprops) && one(p.extract, 60).length > 40).map((p) => ({ t: one(p.title, 120), d: one(p.description, 120), x: cut(p.extract, long), w }));
}
async function duck(env, q) {
  const j = await get(env, "https://api.duckduckgo.com/?" + new URLSearchParams({ q, format: "json", no_html: "1", no_redirect: "1", skip_disambig: "1", t: "error.blue" })), a = typeof j.Answer === "string" ? j.Answer : "";
  const x = one(a, 400) || cut(j.AbstractText, 500) || one(j.Definition, 400); return x ? { t: one(j.Heading, 100), x, s: one(a ? "DuckDuckGo" : j.AbstractText ? j.AbstractSource : j.DefinitionSource, 40) } : null;
}
async function facts(env, t, a) {
  const T = bare(t), A = words(a), fit = (x, y) => { const b = bare(clean(x)), c = words(y); return b === T && (!A.length || A.some((k) => k.length > 2 && c.includes(k)) || bare(y) === bare(a)); };
  try { const l = arr((await get(env, "https://itunes.apple.com/search?" + new URLSearchParams({ term: `${t} ${a}`.trim(), media: "music", entity: "song", limit: "15" }))).results).filter((x) => fit(x.trackName, x.artistName)).sort((x, y) => String(x.releaseDate).localeCompare(String(y.releaseDate)))[0]; if (l) return { y: one(l.releaseDate, 4), al: one(l.collectionName, 100), g: one(l.primaryGenreName, 40) }; } catch (e) { console.log("glo look", one(e && e.message, 80)); }
  const q = (s) => s.replace(/["\\]/g, " "), l = arr((await get(env, "https://musicbrainz.org/ws/2/recording?" + new URLSearchParams({ fmt: "json", limit: "20", query: `recording:"${q(t)}"${a ? ` AND artist:"${q(a)}"` : ""}` }))).recordings).filter((x) => x.score >= 85 && fit(x.title, arr(x["artist-credit"]).map((c) => c.name).join(" "))).sort((x, y) => String(x["first-release-date"] || "9").localeCompare(String(y["first-release-date"] || "9")))[0];
  return l ? { y: one(l["first-release-date"], 4), al: one(arr(l.releases)[0]?.title, 100), g: arr(l.tags).sort((x, y) => y.count - x.count).slice(0, 3).map((x) => one(x.name, 30)).join(", ") } : null;
}
export async function look(env, p, take) {
  const q = one(p.get("q"), 160), t = clean(p.get("t") || ""), a = one(p.get("a"), 100), l = ["nl", "uk"].includes(p.get("l")) ? p.get("l") : "en"; if (!q && !t) return { ok: false, error: "what" };
  const key = new Request("https://error.blue/api/glo/look-cache?" + new URLSearchParams(q ? { q: q.toLowerCase(), l } : { t: bare(t), a: bare(a) })), hit = await caches.default.match(key); if (hit) return hit.json();
  if (!(await take("k", 80, 800))) return { ok: false, error: "enough" };
  const ask = (...f) => Promise.allSettled(f).then((r) => { if (r.every((x) => x.status === "rejected")) throw r[0].reason; for (const x of r) if (x.status === "rejected") console.log("glo look", one(x.reason && x.reason.message, 80)); return r; }); let o;
  if (q) { const quick = duck(env, q).catch((e) => { console.log("glo look", one(e && e.message, 80)); return null; }), r = await ask(wiki(env, l, q, 4, 900), ...(l === "en" ? [] : [wiki(env, "en", q, 3, 900)])).catch((e) => e), short = await quick; if (!Array.isArray(r)) { if (short) return { ok: true, items: [], short }; throw r; } const all = r.flatMap((x) => x.value || []); o = { ok: true, items: all.slice(0, 5), short }; if (!r.every((x) => x.status === "fulfilled")) return o; }
  else {
    const T = bare(t), A = bare(a), main = A.split(" and ")[0], [s, m, f] = await ask(wiki(env, "en", `"${t.replace(/"/g, "")}" ${a} song`, 6, 1500), a ? wiki(env, "en", `${a} musician band`, 4, 700) : [], facts(env, t, a));
    const name = (x) => bare(x.t.replace(/\s*\([^)]*\)\s*$/, "")), about = (x) => bare(x.x + " " + x.d);
    const song = (s.value || []).find((x) => name(x) === T && /\b(song|single|track|composition|aria|tune|carol|instrumental|piece|hymn|anthem)\b/i.test(x.d + " " + x.x.slice(0, 400)) && (!A || about(x).includes(main))) || null, artist = [...(m.value || []), ...(s.value || [])].find((x) => A && (name(x) === A || name(x) === main || name(x) === "the " + A)) || null;
    o = { ok: true, song, artist, facts: f.value || null }; if (![s, m, f].every((x) => x.status === "fulfilled")) return o; }
  await caches.default.put(key, new Response(JSON.stringify(o), { headers: { "content-type": "application/json", "cache-control": "public, max-age=604800" } })); return o;
}
