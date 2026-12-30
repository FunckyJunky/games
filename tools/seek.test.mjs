// node tools/seek.test.mjs : SEEK's server side with made-up answers from every service (no network)
import assert from "node:assert/strict";
const store = new Map();
globalThis.caches = { default: { match: async (k) => store.get(k.url)?.clone(), put: async (k, r) => { store.set(k.url, r); } } };
const calls = []; let mode = "ok";
const A = {
  "api.tavily.com": { results: [{ title: "T <b>1</b>", url: "https://a.com/x", content: "text &amp; more", published_date: "2026-12-29" }] },
  "api.search.brave.com": { web: { results: [{ title: "B", url: "https://a.com/x", description: "d" }] }, results: [{ title: "Bi", url: "https://b.com", thumbnail: { src: "https://i.com/1.jpg" } }] },
  "yacy.searchlab.eu": { channels: [{ items: [{ title: "Y", link: "http://y.org/", description: "p2p" }] }] },
  "my.peer.nl": [{ channels: [{ items: [{ title: "Mine", link: "http://mine.org/", description: "" }] }] }],
  "api2.marginalia-search.com": { results: [{ title: "M", url: "https://m.org/", description: "small" }, { title: "bad", url: "javascript:alert(1)" }] },
  "api.mojeek.com": { response: { status: "OK", results: [{ title: "Mo", url: "https://mo.org", desc: "uk" }] } },
  "api.mwmbl.org": [{ title: [{ value: "Mw", is_bold: true }, { value: "mbl" }], url: "https://w.org", extract: [{ value: "x" }] }],
  "nl.wikipedia.org": { query: { search: [{ title: "Hindenburg (schip)", snippet: "<span>LZ</span> 129" }] } },
  "hn.algolia.com": { hits: [{ title: "HN", url: null, objectID: "7", points: 3, num_comments: 1, created_at: "2026-12-01T00:00:00Z" }] },
  "commons.wikimedia.org": { query: { pages: { 1: { index: 1, title: "File:Ship.jpg", imageinfo: [{ thumburl: "https://u.org/s.jpg", descriptionurl: "https://commons.wikimedia.org/wiki/File:Ship.jpg", extmetadata: { Artist: { value: "<a>Jan</a>" } } }] } } } },
  "api.openverse.org": { results: [{ title: "O", foreign_landing_url: "https://o.org/1", thumbnail: "https://o.org/t.jpg", creator: "Eva", license: "by" }] },
  "archive.org": { response: { docs: [{ identifier: "film1", title: ["Film"], description: "old", year: 1937 }] } },
};
globalThis.fetch = async (u, o = {}) => {
  const x = new URL(u); calls.push({ u: x, o });
  if (mode !== "ok") return new Response("{}", { status: mode });
  if (!A[x.hostname]) throw new TypeError("no host");
  return Response.json(A[x.hostname]);
};
const { handleSeek, SOURCES, peerOf, plain, forumOf } = await import("../src/seek.js");
const ask = async (o, h = {}) => { const url = new URL("https://error.blue/api/seek?" + new URLSearchParams(o)); const r = await handleSeek(new Request(url, { headers: h }), {}, url, { waitUntil() {} }); return { status: r.status, cc: r.headers.get("cache-control"), ...(await r.json()) }; };
const K = { "x-seek-key": "abc" };
for (const [s, x] of Object.entries(SOURCES)) for (const t of x.kinds) {
  if (s === "youtube" || t === "forum") continue;
  const j = await ask({ s, t, q: "zeppelin", l: "nl" }, x.key ? K : {});
  assert(j.ok && j.items.length === 1 && /^https?:/.test(j.items[0].u) && j.items[0].t, s + " " + t + " " + JSON.stringify(j));
}
assert.equal(plain("a &amp; <i>b</i> &#39;c&#x27; &unknown;"), "a & b 'c' &unknown;");
assert.equal((await ask({ s: "tavily", q: "z" })).items[0].t, "T 1");
assert.equal(calls.at(-1).o.headers["x-tavily-access-mode"], "keyless");
await ask({ s: "tavily", q: "z" }, K); assert.equal(calls.at(-1).o.headers.authorization, "Bearer abc");
let n = calls.length; await ask({ s: "tavily", q: "Z" }); assert.equal(calls.length, n, "no key: from the cache");
await ask({ s: "tavily", q: "Z" }, K); assert.equal(calls.length, n + 1, "with a key: never from the cache");
assert(![...store.keys()].some((k) => k.includes("abc")));
assert.equal((await ask({ s: "brave", q: "z" })).why, "key");
assert.equal((await ask({ s: "yacy", q: "mine", peer: "https://my.peer.nl/x?y" })).items[0].t, "Mine");
for (const bad of ["http://a.nl", "https://127.0.0.1", "https://localhost", "https://x.internal", "https://error.blue", "https://u:p@a.nl", "nope"]) assert.equal(peerOf(bad), null, bad);
for (const [u, f] of [["https://x.nl/viewtopic.php?t=12", "old"], ["http://a.com/forum/showthread.php?55", "old"], ["https://s.org/index.php?topic=9.0", "old"], ["https://www.reddit.com/r/a/comments/1/b/", "new"],
  ["https://forum.arduino.cc/t/servo/123", "new"], ["https://gathering.tweakers.net/forum/list_messages/1", "old"], ["https://shop.com/product/4", ""], ["https://forum.x.nl/", ""], ["https://notreddit.com/a", ""]]) assert.equal(forumOf(u), f, u);
A["api.tavily.com"].results.push({ title: "F", url: "https://z.nl/viewtopic.php?t=1", content: "" });
let f = await ask({ s: "tavily", t: "forum", q: "servo" }); assert.deepEqual(f.items.map((i) => [i.t, i.f]), [["F", "old"]]); assert.equal(JSON.parse(calls.at(-1).o.body).query, "servo forum");
A["lemmy.world"] = { posts: [{ post: { name: "L", ap_id: "https://feddit.nl/post/1", body: "" }, counts: { comments: 4 }, community: { name: "ship" } }] };
f = await ask({ s: "lemmy", t: "forum", q: "servo" }); assert.equal(f.items[0].d, "4 replies in ship"); assert.equal(f.items[0].f, "new");
assert.match((await ask({ s: "hn", t: "forum", q: "s2" })).items[0].u, /item\?id=7/);
await ask({ s: "reddit", t: "forum", q: "s3" }); assert.deepEqual(JSON.parse(calls.at(-1).o.body).include_domains, ["reddit.com"]);
await ask({ s: "yacy", t: "forum", q: "s4" }); assert.match(calls.at(-1).u.search, /urlmaskfilter=.*viewtopic/);
assert.equal((await ask({ s: "constructor", q: "z" })).status, 400);
assert.equal((await ask({ s: "wiki", q: " " })).status, 400);
assert.equal((await ask({ s: "wiki", q: "z" }, { "sec-fetch-site": "cross-site" })).status, 403);
for (const [code, why] of [[429, "limit"], [500, "down"], [401, "badkey"]]) { mode = code; assert.equal((await ask({ s: "wiki", q: "fail" + code })).why, why); }
{ const x = await ask({ s: "tavily", q: "f2" }); assert.equal(x.why, "limit"); assert.equal(x.self.u, "https://api.tavily.com/search"); assert(!JSON.stringify(await ask({ s: "tavily", q: "f2" }, K)).includes("abc")); }
assert.equal((await ask({ s: "yacy", q: "f3" })).why, "down");
mode = "ok";
await ask({ s: "tavily", t: "forum", q: "boot", d: "old", l: "nl", x: 1 }); let bd = JSON.parse(calls.at(-1).o.body); assert.deepEqual([bd.start_date, bd.end_date, bd.country], ["1995-01-01", "2009-12-31", "netherlands"]);
assert.equal((await ask({ s: "hn", q: "boot", d: "mid" })).dated, true); assert.match(calls.at(-1).u.searchParams.get("numericFilters"), /^created_at_i>1262304000,created_at_i<1577836800$/);
await ask({ s: "brave", q: "boot", d: "old" }, K); assert.equal(calls.at(-1).u.searchParams.get("freshness"), "1995-01-01to2009-12-31");
assert.equal((await ask({ s: "wiki", q: "boot", d: "old" })).dated, undefined);
await ask({ s: "tavily", t: "forum", q: "човен", l: "uk", x: 1 }); assert.match(JSON.parse(calls.at(-1).o.body).query, /форум$/);
// dead threads
const html = globalThis.fetch;
globalThis.HTMLRewriter = class { on() { return this; } transform(r) { return r; } };
globalThis.fetch = async (u, o) => { calls.push({ u: new URL(u), o }); u = String(u);
  if (u.startsWith("https://web.archive.org/")) return new Response("<p>", { headers: { "content-type": "text/html" } });
  if (u.includes("dead")) throw new TypeError("dns"); if (u.includes("lost")) return new Response("", { status: 404 }); if (u.includes("shut")) return new Response("", { status: 403 });
  return new Response("<p>", { headers: { "content-type": "text/html" } }); };
const go = async (u, h = { "sec-fetch-site": "same-origin" }) => { const url = new URL("https://error.blue/api/seek/open?u=" + encodeURIComponent(u)); const r = await handleSeek(new Request(url, { headers: h }), {}, url, { waitUntil() {} }); return r.headers.get("location") || r.status; };
assert.equal(await go("http://live.nl/viewtopic.php?t=1"), "http://live.nl/viewtopic.php?t=1");
assert.equal(await go("http://shut.nl/viewtopic.php?t=1"), "http://shut.nl/viewtopic.php?t=1");
for (const x of ["dead", "lost"]) assert.equal(await go(`http://${x}.nl/viewtopic.php?t=1`), `https://web.archive.org/web/2/http://${x}.nl/viewtopic.php?t=1`);
assert.equal(await go("http://live.nl/viewtopic.php?t=1", {}), 403);
assert.equal(await go("https://evil.com/login"), 403);
globalThis.fetch = html;
console.log("seek: all good");
