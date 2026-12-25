// glo_song.js: half a minute of a real song, for Glovia (error.blue/other/glovia). GET /api/glo/song?q=title artist -> {ok, t: title, a: artist, u: preview, l: page}
// The preview and the page come from Apple's public iTunes Search; the phone streams it from Apple itself, nothing is kept here but the answer, for a day.
// GLO_SONG_URL: a pretend one, for tests.
const one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), plain = (s) => one(s, 200).toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[^\p{L}\p{N} ]+/gu, " ").split(" ").filter(Boolean);
export async function song(env, q, artist, take) {
  q = one(q, 100); artist = one(artist, 80); if (!q) return { ok: false, error: "what" };
  const u = (env.GLO_SONG_URL || "https://itunes.apple.com") + "/search?" + new URLSearchParams({ term: `${q} ${artist}`.trim(), media: "music", entity: "song", limit: "12", country: "NL" }), key = new Request("https://error.blue/api/glo/song-cache?u=" + encodeURIComponent(u)), hit = await caches.default.match(key); if (hit) return hit.json();
  if (!(await take("s", 30, 300))) return { ok: false, error: "enough" };
  const r = await fetch(u, { headers: { accept: "application/json" }, signal: AbortSignal.timeout(8000) }); if (!r.ok) throw new Error("itunes " + r.status);
  // only the song that was meant: the words of the title are in it, and it's by that artist. Rather nothing than another song
  const T = plain(q), A = plain(artist), l = ((await r.json()).results || []).filter((x) => /^https:\/\/[\w.-]+\.(itunes\.apple\.com|mzstatic\.com)\//.test(x.previewUrl || "") || (env.GLO_SONG_URL && x.previewUrl)).filter((x) => { const t = plain(x.trackName), a = plain(x.artistName); return T.every((w) => t.includes(w)) && (!A.length || A.some((w) => w.length > 2 && a.includes(w))); });
  const odd = (x) => (/karaoke|tribute|cover|instrumental|remix|live/i.test(`${x.trackName} ${x.collectionName} ${x.artistName}`) ? 1 : 0), x = l.sort((a, b) => odd(a) - odd(b))[0];
  const o = x ? { ok: true, t: one(x.trackName, 100), a: one(x.artistName, 80), u: x.previewUrl, l: /^https:\/\/(music|itunes)\.apple\.com\//.test(x.trackViewUrl || "") ? x.trackViewUrl : "" } : { ok: false, error: "none" };
  await caches.default.put(key, new Response(JSON.stringify(o), { headers: { "content-type": "application/json", "cache-control": "public, max-age=86400" } })); return o;
}
