// seek.js: SEEK (error.blue/search), their own search engine: it asks several search services at once and mixes the answers.
//
//   GET /api/seek?s=SOURCE&t=web|forum|img|news|vid&q=...[&p=1][&l=nl|en|uk][&x=1][&d=old|mid|new|year][&peer=https://my-yacy-peer]
//       -> {ok:true, s, ms, items:[{t, u, d, img, date, by, f}]}   t = title, u = link, d = text, by = maker / channel, f = old|new forum
//          dated:true = the service itself kept to the period asked for (d); x=1 = only that language, as far as it can
//        | {ok:false, s, why:"key"|"limit"|"slow"|"down"|"badkey"}
//
//   GET /api/seek/peek?u=FORUM_THREAD -> {ok:true, text} the first post, or {ok:false, why:"gone"|"shut"|"empty"|"slow"}
//          archived:true = the thread itself is gone, this is from the Internet Archive
//   GET /api/seek/open?u=FORUM_THREAD -> goes to the thread, or to its saved copy when it is gone. Only from the page itself.
//
// One request per source, so the page can show each answer as it comes in; ranking is done in the page (public/search/).
// Keys are the visitor's own: sent as X-Seek-Key, used for this one request, never stored or logged, and those answers
// are never cached. Answers without a key stay 10 minutes in the edge cache, to go easy on the free services.
// YaCy is a search engine run by its users together. Each peer answers for the whole network; YACY has public ones, tried
// side by side, and a visitor can name their own peer.

import { handleYt } from "./yt.js";

const UA = "SEEK/1.0 (+https://error.blue/search)";
const N = 20;
const YACY = ["https://yacy.searchlab.eu", "https://search.lomig.me", "https://yacy.ecosys.eu", "https://search.webproject.link"];

const json = (o, status = 200, age = 0) => new Response(JSON.stringify(o), {
  status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": age ? "public, max-age=" + age : "no-store" },
});

const ENT = { amp: "&", lt: "<", gt: ">", quot: '"', apos: "'", nbsp: " ", hellip: "…", ndash: "–", mdash: "—" };
export function plain(s, max = 320) {
  const t = String(s ?? "").replace(/<[^>]*>/g, "")
    .replace(/&(#x[0-9a-f]+|#\d+|[a-z]+);/gi, (m, e) => {
      if (e[0] !== "#") return ENT[e.toLowerCase()] ?? m;
      const n = /^#x/i.test(e) ? parseInt(e.slice(2), 16) : +e.slice(1);
      return n > 0 && n < 0x110000 ? String.fromCodePoint(n) : "";
    }).replace(/\s+/g, " ").trim();
  return t.length > max ? t.slice(0, max - 1).trimEnd() + "…" : t;
}
const link = (u) => { try { const x = new URL(u); return /^https?:$/.test(x.protocol) ? x.href : ""; } catch { return ""; } };
const item = (t, u, d, more = {}) => ({ t: plain(t, 160), u: link(u), d: plain(d), ...more });
const qs = (o) => new URLSearchParams(Object.entries(o).filter(([, v]) => v !== undefined && v !== "")).toString();

// Forums: the services are asked for "... forum" and only links that look like a thread or board stay. "old" = the forum
// programs of 1998-2010 (phpBB, vBulletin, SMF, IPB, ...), "new" = Reddit, Lemmy, Hacker News, Discourse and the rest.
const OLD_FORUM = /viewtopic|viewforum|showthread|showtopic|forumdisplay|viewthread|printthread|threadview|ubbthreads|ultimatebb|yabb|postlist|\/bbs\/|[?;&](topic|board|act)=|\/(threads?|topics?)\/[^/]*\.(html?|php)|\/f\d+\/.*\d+\.html|\/list_messages\//i;
const NEW_FORUM = /(^|\.)(reddit\.com|news\.ycombinator\.com|lemmy\.\w+|stackexchange\.com|stackoverflow\.com)$/i;
const BOARD_HOST = /(^|\.)(forums?|community|boards?|discuss|discourse|gathering|talk|bbs)\./i;
const BOARD_PATH = /\/(forums?|community|discussions?|boards?|threads?|topics?|topic|onderwerp|t)\/.+/i;
export function forumOf(u) {
  try {
    const x = new URL(u), rest = x.pathname + x.search;
    if (NEW_FORUM.test(x.hostname)) return "new";
    if (OLD_FORUM.test(rest)) return "old";
    return (BOARD_HOST.test(x.hostname) && rest.length > 1) || BOARD_PATH.test(rest) ? "new" : "";
  } catch { return ""; }
}
const asForum = (q, l) => (/\bforums?\b|форум/i.test(q) ? q : q + (l === "uk" ? " форум" : " forum"));

// d -> [from, to]
export function period(d, now = new Date()) {
  const y = now.getUTCFullYear(), today = now.toISOString().slice(0, 10);
  return { old: ["1995-01-01", "2009-12-31"], mid: ["2010-01-01", "2019-12-31"], new: ["2020-01-01", today], year: [y + "-01-01", today] }[d] || null;
}
const COUNTRY = { nl: "netherlands", uk: "ukraine" };

class Why extends Error { constructor(why) { super(why); this.why = why; } }
async function get(u, opt = {}, ms = 7000) {
  let r;
  try { r = await fetch(u, { ...opt, headers: { "user-agent": UA, accept: "application/json", ...opt.headers }, signal: AbortSignal.timeout(ms) }); }
  catch (e) { throw new Why(e.name === "TimeoutError" ? "slow" : "down"); }
  if (r.status === 401 || r.status === 403) throw new Why("badkey");
  if (r.status === 402 || r.status === 429 || r.status === 432 || r.status === 433) throw new Why("limit");
  if (!r.ok) throw new Why("down");
  try { return await r.json(); } catch { throw new Why("down"); }
}

async function tavily({ p, key, span, l, x }, what) {
  if (p > 1) return [];
  const j = await get("https://api.tavily.com/search", {
    method: "POST",
    headers: { "content-type": "application/json", ...(key ? { authorization: "Bearer " + key } : { "x-tavily-access-mode": "keyless" }) },
    body: JSON.stringify({ max_results: N, search_depth: "basic", include_published_date: true,
      ...(span ? { start_date: span[0], end_date: span[1] } : {}), ...(x && COUNTRY[l] && what.topic === "general" ? { country: COUNTRY[l] } : {}), ...what }),
  }, 9000).catch((e) => { throw !key && e.why === "badkey" ? new Why("limit") : e; });
  if (!Array.isArray(j.results)) throw new Why("limit");   // past the free limit it explains itself in words
  return j.results.map((r) => item(r.title, r.url, r.content, { date: r.published_date || "" }));
}

// name -> { kinds, key: "must" when it only works with a key, ask({q, t, p, l, key, peer, env, ctx}) -> items }
export const SOURCES = {
  tavily: { kinds: ["web", "news", "forum"], dated: true, ask: (o) => tavily(o, { query: o.t === "forum" ? asForum(o.q, o.l) : o.q, topic: o.t === "news" ? "news" : "general" }) },
  // Reddit no longer lets small sites search it directly, so this is Tavily looking only at reddit.com
  reddit: { kinds: ["forum"], dated: true, ask: (o) => tavily(o, { query: o.q, topic: "general", include_domains: ["reddit.com"] }) },
  brave: { kinds: ["web", "forum", "img", "news", "vid"], key: "must", dated: true, async ask({ q, t, p, l, key, span }) {
    const kind = { web: "web", forum: "web", img: "images", news: "news", vid: "videos" }[t];
    if (p > 10 || (t === "img" && p > 1)) return [];
    const j = await get(`https://api.search.brave.com/res/v1/${kind}/search?` + qs({
      q: t === "forum" ? asForum(q, l) : q, freshness: span && t !== "img" ? span.join("to") : undefined, count: t === "img" ? 60 : N, offset: t === "img" ? undefined : p - 1, country: { nl: "NL", uk: "ALL" }[l] || "US", search_lang: l,
      safesearch: t === "img" ? "strict" : "moderate", text_decorations: t === "web" || t === "forum" ? "false" : undefined }), { headers: { "x-subscription-token": key } });
    const page = t === "web" || t === "forum", list = page ? [...((t === "forum" && j.discussions?.results) || []), ...(j.web?.results || [])] : j.results;
    return (list || []).map((r) => item(r.title, r.url, r.description, {
      date: r.page_age || r.age || "", img: page ? "" : link(r.thumbnail?.src), by: r.video?.creator || r.source || r.meta_url?.hostname || "" }));
  } },
  yacy: { kinds: ["web", "forum"], async ask({ q, t, p, peer, l, x }) {
    const path = "/yacysearch.json?" + qs({ query: q, resource: "global", verify: "false", contentdom: "text", lr: x ? "lang_" + l : undefined,
      urlmaskfilter: t === "forum" ? ".*(viewtopic|showthread|viewthread|showtopic|forum|topic|thread).*" : undefined, startRecord: (p - 1) * N, maximumRecords: N });
    const one = async (base) => {
      const j = await get(base + path, {}, 9000);
      const list = (Array.isArray(j) ? j[0] : j)?.channels?.[0]?.items;
      if (!Array.isArray(list)) throw new Why("down");
      if (!list.length) throw new Why("none");               // let a peer that did find something win
      return list.map((r) => item(r.title, r.link, r.description, { date: r.pubDate || "" }));
    };
    try { return await Promise.any((peer ? [peer] : YACY).map(one)); }
    catch (e) {
      const whys = (e.errors || []).map((x) => x.why);
      if (whys.includes("none")) return [];
      throw new Why(whys.includes("slow") ? "slow" : "down");
    }
  } },
  marginalia: { kinds: ["web", "forum"], async ask({ q, t, p }) {
    const j = await get("https://api2.marginalia-search.com/search?" + qs({ query: t === "forum" ? asForum(q, "") : q, count: t === "forum" ? 100 : N, page: p, nsfw: 1 }), { headers: { "api-key": "public" } });
    return (j.results || []).map((r) => item(r.title, r.url, r.description));
  } },
  mojeek: { kinds: ["web", "forum"], key: "must", async ask({ q, t, p, key }) {
    const j = await get("https://api.mojeek.com/search?" + qs({ q: t === "forum" ? asForum(q, "") : q, api_key: key, fmt: "json", t: N, s: (p - 1) * N + 1, safe: 1 }));
    const r = j.response || {};
    if (r.status && r.status !== "OK") throw new Why(/key|auth|access/i.test(r.status) ? "badkey" : /limit|quota|credit/i.test(r.status) ? "limit" : "down");
    return (r.results || []).map((x) => item(x.title, x.url, x.desc));
  } },
  mwmbl: { kinds: ["web"], async ask({ q, p }) {
    if (p > 1) return [];
    const j = await get("https://api.mwmbl.org/api/v1/search/?" + qs({ s: q }));
    const text = (v) => (Array.isArray(v) ? v.map((x) => x?.value ?? "").join("") : v);
    return (Array.isArray(j) ? j : j.results || []).slice(0, N).map((r) => item(text(r.title), r.url, text(r.extract)));
  } },
  wiki: { kinds: ["web"], async ask({ q, p, l }) {
    const j = await get(`https://${l}.wikipedia.org/w/api.php?` + qs({ action: "query", list: "search", srsearch: q, srlimit: 8, sroffset: (p - 1) * 8, format: "json" }));
    return (j.query?.search || []).map((r) => item(r.title + " - Wikipedia", `https://${l}.wikipedia.org/wiki/` + encodeURIComponent(r.title.replace(/ /g, "_")), r.snippet));
  } },
  hn: { kinds: ["web", "news", "forum"], dated: true, async ask({ q, t, p, span }) {
    const j = await get(`https://hn.algolia.com/api/v1/${t === "news" ? "search_by_date" : "search"}?` + qs({ query: q, tags: "story", hitsPerPage: 12, page: p - 1, numericFilters: [t === "forum" && "num_comments>2", span && "created_at_i>" + Date.parse(span[0]) / 1000, span && "created_at_i<" + (Date.parse(span[1]) / 1000 + 86400)].filter(Boolean).join(",") || undefined }));
    return (j.hits || []).map((r) => item(r.title, (t !== "forum" && r.url) || "https://news.ycombinator.com/item?id=" + r.objectID,
      `${r.points || 0} points and ${r.num_comments || 0} comments on Hacker News`, { date: r.created_at || "" }));
  } },
  lemmy: { kinds: ["forum"], async ask({ q, p }) {
    const j = await get("https://lemmy.world/api/v3/search?" + qs({ q, type_: "Posts", sort: "TopAll", listing_type: "All", limit: N, page: p }));
    return (j.posts || []).filter((r) => !r.post?.nsfw).map((r) => item(r.post.name, r.post.ap_id, r.post.body || `${r.counts?.comments || 0} replies in ${r.community?.name || "Lemmy"}`,
      { date: r.post.published || "", f: "new" }));
  } },
  commons: { kinds: ["img"], async ask({ q, p }) {
    const j = await get("https://commons.wikimedia.org/w/api.php?" + qs({ action: "query", generator: "search", gsrnamespace: 6, gsrsearch: q + " filetype:bitmap",
      gsrlimit: 30, gsroffset: (p - 1) * 30, prop: "imageinfo", iiprop: "url|extmetadata", iiextmetadatafilter: "Artist|LicenseShortName", iiurlwidth: 480, format: "json" }));
    return Object.values(j.query?.pages || {}).sort((a, b) => a.index - b.index).map((r) => {
      const i = r.imageinfo?.[0] || {}, m = i.extmetadata || {};
      return item(r.title.replace(/^File:|\.\w+$/g, ""), i.descriptionurl, "", { img: link(i.thumburl), by: plain([m.Artist?.value, m.LicenseShortName?.value].filter(Boolean).join(", "), 80) });
    });
  } },
  openverse: { kinds: ["img"], async ask({ q, p }) {
    const j = await get("https://api.openverse.org/v1/images/?" + qs({ q, page_size: 20, page: p }));
    return (j.results || []).map((r) => item(r.title || "Untitled", r.foreign_landing_url, "", { img: link(r.thumbnail || r.url), by: plain([r.creator, "CC " + (r.license || "").toUpperCase()].filter(Boolean).join(", "), 80) }));
  } },
  youtube: { kinds: ["vid"], async ask({ q, p, request, env, ctx }) {
    if (p > 1) return [];
    const u = new URL("https://error.blue/api/yt/search?" + qs({ q, n: 20 }));
    const j = await (await handleYt(new Request(u, { headers: request.headers }), env, u, ctx)).json();
    if (!Array.isArray(j.items)) throw new Why("down");
    return j.items.map((r) => item(r.title, "https://www.youtube.com/watch?v=" + r.id, "", { img: `https://i.ytimg.com/vi/${r.id}/mqdefault.jpg`, by: [r.channel, r.dur].filter(Boolean).join(" · "), date: r.ago || "" }));
  } },
  archive: { kinds: ["vid"], async ask({ q, p }) {
    const j = await get("https://archive.org/advancedsearch.php?" + qs({ q: `(${q.replace(/[^\p{L}\p{N}\s'-]/gu, " ")}) AND mediatype:movies`, rows: 16, page: p, output: "json" })
      + "&fl[]=identifier&fl[]=title&fl[]=description&fl[]=creator&fl[]=year");
    const one = (v) => (Array.isArray(v) ? v[0] : v) || "";
    return (j.response?.docs || []).map((r) => item(one(r.title), "https://archive.org/details/" + r.identifier, one(r.description),
      { img: "https://archive.org/services/img/" + r.identifier, by: plain(["Internet Archive", one(r.creator)].filter(Boolean).join(" · "), 80), date: String(r.year || "") }));
  } },
};

// a visitor's own YaCy peer: a public https address, nothing else of it is used
export function peerOf(s) {
  try {
    const u = new URL(s);
    if (u.protocol !== "https:" || u.username || !/\.[a-z]{2,}$/i.test(u.hostname) || /(^|\.)(local|internal|error\.blue)$/i.test(u.hostname)) return null;
    return u.origin;
  } catch { return null; }
}

// The first post of a thread. Tried in this order: the places forum programs keep it, then the page's own description.
const POSTS = [".message-body .bbWrapper", "[id^=post_message_]", ".postbody .content", ".cooked", "[itemprop=articleBody]", "[itemprop=text]", ".messagecontent", ".post_body",
  ".post .inner", ".entry-content[data-role=commentContent]", "[data-role=commentContent]", ".postbody", ".postcontent", ".post-content", ".post-message", ".message-content", ".post"];
export async function firstPost(html) {
  const got = POSTS.map(() => ({ done: false, open: false, text: "" })), meta = { text: "" };
  let quiet = 0;
  let r = new HTMLRewriter()
    .on("meta[property='og:description'], meta[name=description]", { element(e) { const c = e.getAttribute("content") || ""; if (c.length > meta.text.length) meta.text = c; } })
    .on("script, style, blockquote, .signature, .quotetitle, .quoteheader", { element(e) { quiet++; e.onEndTag(() => { quiet--; }); } })
    .on("br, p, li", { element() { for (const g of got) if (g.open) g.text += " "; } });
  POSTS.forEach((sel, i) => {
    const g = got[i];
    r = r.on(sel, {
      element(e) { if (g.done || g.open) return; g.open = true; try { e.onEndTag(() => { g.open = false; g.done = plain(g.text).length > 30; if (!g.done) g.text = ""; }); } catch { g.open = false; } },
      text(t) { if (g.open && !quiet && g.text.length < 3000) g.text += t.text; },
    });
  });
  await r.transform(new Response(html)).text();
  const hit = got.find((g) => plain(g.text).length > 30);
  return plain(hit ? hit.text : plain(meta.text, 5000), 700);
}
const forumLink = (u) => {
  u = link(u);
  const host = u && new URL(u).hostname;
  return u && forumOf(u) && /\.[a-z]{2,}$/i.test(host) && !/(^|\.)error\.blue$/i.test(host) ? u : "";
};
const WAYBACK = "https://web.archive.org/web/";
async function page(u, ms) {
  let r;
  try { r = await fetch(u, { headers: { "user-agent": UA, accept: "text/html" }, signal: AbortSignal.timeout(ms) }); }
  catch { return { why: "gone" }; }   // no such site any more, or it never answers
  const drop = (why) => { r.body?.cancel().catch(() => {}); return { why }; };
  if (r.status === 404 || r.status === 410 || r.status >= 520) return drop("gone");
  // a thread that sends you to a front page is gone too
  if (r.redirected && !u.startsWith(WAYBACK) && new URL(r.url).pathname.length < 2 && !new URL(r.url).search) return drop("gone");
  if (!r.ok) return drop("shut");
  return { r };
}
async function read({ r }) {
  const type = r.headers.get("content-type") || "";
  if (!/html/i.test(type)) { r.body?.cancel().catch(() => {}); return ""; }
  const parts = [], rd = r.body.getReader();
  let size = 0, at = 0;
  while (size < 6e5) { const { done, value } = await rd.read(); if (done) break; parts.push(value); size += value.length; }
  rd.cancel().catch(() => {});
  const bytes = new Uint8Array(size);
  for (const x of parts) { bytes.set(x, at); at += x.length; }
  const set = (/charset=["']?([\w-]+)/i.exec(type) || /charset=["']?([\w-]+)/i.exec(new TextDecoder("latin1").decode(bytes.subarray(0, 3000))) || [])[1] || "utf-8";   // old forums are often not utf-8
  let html;
  try { html = new TextDecoder(set).decode(bytes); } catch { html = new TextDecoder().decode(bytes); }
  return firstPost(html);
}
async function peek(u, ctx) {
  u = forumLink(u);
  if (!u) return json({ ok: false, why: "empty" }, 400);
  const ck = new Request("https://error.blue/api/seek/peek?" + qs({ v: 2, u })), hit = await caches.default.match(ck);
  if (hit) return new Response(hit.body, { headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
  let text = "", archived;
  try {
    const hn = /^https:\/\/news\.ycombinator\.com\/item\?id=(\d+)/.exec(u);
    if (hn) {
      const j = await get("https://hn.algolia.com/api/v1/items/" + hn[1]);
      text = plain(j.text || j.children?.find((c) => c.text)?.text || "", 700);
    } else {
      let got = await page(u, 6000);
      if (got.why === "gone") { got = await page(WAYBACK + "2id_/" + u, 12000); archived = true; }
      if (got.why) return json({ ok: false, why: archived ? "gone" : got.why });
      text = await read(got);
    }
  } catch { return json({ ok: false, why: "slow" }); }
  if (!text) return json({ ok: false, why: "empty" });
  const out = { ok: true, archived, text };
  ctx.waitUntil(caches.default.put(ck, json(out, 200, 86400)));
  return json(out);
}
async function open(request, u) {
  u = forumLink(u);
  // same-origin only, so nobody can use error.blue to disguise a link
  if (!u || request.headers.get("sec-fetch-site") !== "same-origin") return json({ error: "only from error.blue/search" }, 403);
  const got = await page(u, 5000);
  got.r?.body?.cancel().catch(() => {});
  return new Response(null, { status: 302, headers: { location: got.why === "gone" ? WAYBACK + "2/" + u : u, "cache-control": "no-store", "referrer-policy": "no-referrer" } });
}

export async function handleSeek(request, env, url, ctx) {
  if (request.method !== "GET") return json({ error: "GET only" }, 405);
  if (request.headers.get("sec-fetch-site") === "cross-site") return json({ error: "only for error.blue/search" }, 403);
  if (url.pathname === "/api/seek/open") return open(request, url.searchParams.get("u") || "");
  if (url.pathname === "/api/seek/peek") return peek(url.searchParams.get("u") || "", ctx);
  const g = (k) => url.searchParams.get(k) || "";
  const s = g("s"), t = g("t") || "web", src = Object.hasOwn(SOURCES, s) ? SOURCES[s] : null;
  const q = g("q").replace(/\s+/g, " ").trim().slice(0, 200), p = Math.min(20, Math.max(1, parseInt(g("p"), 10) || 1)), l = ["nl", "uk"].includes(g("l")) ? g("l") : "en";
  const x = g("x") === "1", d = g("d"), span = period(d);
  if (!src || !src.kinds.includes(t)) return json({ error: "unknown source" }, 400);
  if (!q) return json({ error: "no question" }, 400);
  const key = (request.headers.get("x-seek-key") || "").replace(/[^\x21-\x7e]/g, "").slice(0, 200);
  if (src.key === "must" && !key) return json({ ok: false, s, why: "key" });
  const peer = g("peer") ? peerOf(g("peer")) : "";
  if (peer === null) return json({ ok: false, s, why: "peer" });

  const cache = !key && !peer ? caches.default : null;
  const ck = cache && new Request("https://error.blue/api/seek?" + qs({ v: 2, s, t, p, l, x: x ? 1 : "", d: span ? d : "", q: q.toLowerCase() }));
  const hit = cache && await cache.match(ck);
  if (hit) return new Response(hit.body, { headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
  const t0 = Date.now();
  try {
    const items = (await src.ask({ q, t, p, l, x, span, key, peer, request, env, ctx })).filter((i) => i.u && i.t && (t !== "img" || i.img) && (t !== "forum" || (i.f ||= forumOf(i.u))));
    const out = { ok: true, s, ms: Date.now() - t0, ...(span && src.dated ? { dated: true } : {}), items };
    if (cache && items.length) ctx.waitUntil(cache.put(ck, json(out, 200, 600)));
    return json(out);
  } catch (e) { return json({ ok: false, s, ms: Date.now() - t0, why: e.why || "down" }); }
}
