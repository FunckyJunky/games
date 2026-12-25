// glo_song.js: half a minute of a real song, for Glovia (error.blue/other/glovia). GET /api/glo/song?q=title artist -> {ok, t: title, a: artist, u: preview, l: page, s: whose}
// The preview and the page come from Apple's public iTunes Search, or else from Deezer's; the phone streams it from there itself. Only the answer is kept, a day at most.
// GLO_SONG_URL: a pretend one, for tests.
const one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), plain = (s) => one(s, 200).toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[^\p{L}\p{N} ]+/gu, " ").split(" ").filter(Boolean);
export async function song(env, q, artist, take) {
  q = one(q, 100); artist = one(artist, 80); if (!q) return { ok: false, error: "what" };
  const u = (env.GLO_SONG_URL || "https://itunes.apple.com") + "/search?" + new URLSearchParams({ term: `${q} ${artist}`.trim(), media: "music", entity: "song", limit: "12", country: "NL" }), key = new Request("https://error.blue/api/glo/song-cache?u=" + encodeURIComponent(u)), hit = await caches.default.match(key); if (hit) return hit.json();
  if (!(await take("s", 30, 300))) return { ok: false, error: "enough" };
  // only the song that was meant: the words of the title are in it, and it's by that artist. Rather nothing than another song
  const T = plain(q), A = plain(artist), odd = (x) => (/karaoke|tribute|cover|instrumental|remix|live/i.test(`${x.t} ${x.n || ""} ${x.a}`) ? 1 : 0), pick = (l) => l.filter((x) => { const t = plain(x.t), a = plain(x.a); return x.u && T.every((w) => t.includes(w)) && (!A.length || A.some((w) => w.length > 2 && a.includes(w))); }).sort((a, b) => odd(a) - odd(b))[0];
  const get = async (url) => { const r = await fetch(url, { headers: { accept: "application/json", "user-agent": "Glovia/1.0 (https://error.blue)" }, signal: AbortSignal.timeout(7000) }); if (!r.ok) throw new Error(new URL(url).host + " " + r.status); return r.json(); };
  let x = null, no = "", keep = 86400;
  try { x = pick(((await get(u)).results || []).map((y) => ({ t: one(y.trackName, 100), a: one(y.artistName, 80), n: one(y.collectionName, 100), u: env.GLO_SONG_URL || /^https:\/\/[\w.-]+\.(itunes\.apple\.com|mzstatic\.com)\//.test(y.previewUrl || "") ? y.previewUrl : "", l: /^https:\/\/(music|itunes)\.apple\.com\//.test(y.trackViewUrl || "") ? y.trackViewUrl : "", s: "Apple Music" }))); } catch (e) { no = one(e && e.message, 80); }
  // Apple does not always answer a server. Deezer's previews work for a quarter of an hour, so that answer is not kept long
  if (!x && !env.GLO_SONG_URL) try { x = pick(((await get("https://api.deezer.com/search?" + new URLSearchParams({ q: `${q} ${artist}`.trim(), limit: "15" }))).data || []).map((y) => ({ t: one(y.title, 100), a: one(y.artist && y.artist.name, 80), n: one(y.album && y.album.title, 100), u: /^https:\/\/[\w.-]+\.dzcdn\.net\//.test(y.preview || "") ? y.preview : "", l: /^https:\/\/www\.deezer\.com\//.test(y.link || "") ? y.link : "", s: "Deezer" }))); keep = 300; no = ""; } catch (e) { no += " " + one(e && e.message, 80); }
  if (!x && no) { console.log("glo song", no); return { ok: false, error: "busy" }; }
  const o = x ? { ok: true, t: x.t, a: x.a, u: x.u, l: x.l, s: x.s } : { ok: false, error: "none" };
  await caches.default.put(key, new Response(JSON.stringify(o), { headers: { "content-type": "application/json", "cache-control": "public, max-age=" + keep } })); return o;
}
