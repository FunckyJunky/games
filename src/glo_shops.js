// glo_shops.js: shops and other places near them with their opening hours, for Glovia (error.blue/other/glovia).
//   GET /api/glo/shops?la=&lo=&q=words -> {ok, items: [{n: name, k: kind, h: opening hours as OpenStreetMap writes them, s: street, m: metres, p: phone}]}, nearest first
// A kind of place (bakery, bakker, аптека) or a name (Albert Heijn). From OpenStreetMap (ODbL), asked by this server with the place rounded to about 100 m:
// a kind at the open Overpass server of private.coffee, a name at Nominatim, and each as a second way for the other. Kept half a day. GLO_SHOP_URL: a pretend one, for tests.
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)", one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), arr = (a) => (Array.isArray(a) ? a : []);
const metres = (a, b, c, d) => { const k = Math.PI / 180, x = (d - b) * k * Math.cos(((a + c) / 2) * k), y = (c - a) * k; return Math.round(Math.hypot(x, y) * 6371e3); };
// [the words, the tag in the map]. The first that fits counts
export const KINDS = [
  [/super ?m[ae]rkt?|supermarket|grocer|boodschappen|супермаркет|продукт/i, "shop=supermarket"], [/baker|bakker|bread|brood|пекарн|хліб/i, "shop=bakery"], [/pharmac|apothe|chemist|аптек/i, "amenity=pharmacy"], [/drogist|drugstore/i, "shop=chemist"],
  [/snack|friet|fast ?food|chips|kebab|shoarma|фастфуд/i, "amenity=fast_food"], [/restaurant|eat out|uit eten|eten gaan|ресторан/i, "amenity=restaurant"], [/caf[eé]|coffee|koffie|кав/i, "amenity=cafe"], [/\bbar\b|\bpub\b|kroeg|бар\b/i, "amenity~pub|bar"],
  [/hardware|diy|bouwmarkt|doe.het.zelf|будівельн|інструмент/i, "shop~doityourself|hardware"], [/electronic|elektronica|computer|електронік/i, "shop~electronics|computer"], [/cloth|kleding|kleren|одяг/i, "shop=clothes"], [/book|boek|книг/i, "shop=books"], [/flower|bloem|квіт/i, "shop=florist"],
  [/barber|hairdress|kapper|перукар/i, "shop=hairdresser"], [/petrol|gas station|fuel|tankstation|benzine|заправк/i, "amenity=fuel"], [/\batm\b|cash|pin ?automaat|geldautomaat|банкомат/i, "amenity=atm"], [/\bbank\b|банк/i, "amenity=bank"], [/post ?office|postkantoor|пошт/i, "amenity=post_office"],
  [/doctor|huisarts|лікар/i, "amenity=doctors"], [/dentist|tandarts|стоматолог/i, "amenity=dentist"], [/librar|biblioth?ee?k|бібліотек/i, "amenity=library"], [/cinema|bioscoop|movie|кінотеатр/i, "amenity=cinema"], [/bike|bicycle|fiets|велосипед/i, "shop=bicycle"], [/\bgym\b|fitness|sportschool|спортзал/i, "leisure=fitness_centre"],
  [/swim|zwembad|басейн/i, "leisure=swimming_pool"], [/museum|музей/i, "tourism=museum"], [/toilet|wc\b|туалет/i, "amenity=toilets"], [/market\b|markt\b|ринок/i, "amenity=marketplace"], [/slager|butcher|м.ясн/i, "shop=butcher"], [/pet|dieren/i, "shop=pet"], [/shoe|schoen|взутт/i, "shop=shoes"], [/kringloop|second ?hand|charity|thrift/i, "shop~second_hand|charity"], [/ice ?cream|ijs(salon|je)?\b|морозив/i, "amenity=ice_cream"], [/hotel|готел/i, "tourism=hotel"],
];
const get = async (env, u, o = {}) => { const r = await fetch(env.GLO_SHOP_URL ? env.GLO_SHOP_URL + "?u=" + encodeURIComponent(u) : u, { ...o, headers: { "user-agent": UA, accept: "application/json", ...(o.headers || {}) }, signal: AbortSignal.timeout(9000) }); if (!r.ok) throw new Error(new URL(u).host + " " + r.status); return r.json(); };
const row = (t, la, lo, n) => ({ n: one(n || t.name || t.brand, 80), k: one(t.shop && t.shop !== "yes" ? t.shop : t.amenity || t.leisure || t.tourism, 30).replace(/_/g, " "), h: one(t.opening_hours, 200), s: one([t["addr:street"], t["addr:housenumber"]].filter(Boolean).join(" "), 80), p: one(t.phone || t["contact:phone"], 30), la: +la, lo: +lo });
async function overpass(env, la, lo, tag, name) {
  const [, k, op, v] = /^(\w+)([=~])(.+)$/.exec(tag || "") || [], f = k ? (op === "=" ? `[${k}=${v}]` : `[${k}~"^(${v})$"]`) : `[~"^(name|brand)$"~"${name.replace(/[^\p{L}\p{N} ]+/gu, ".?")}",i]`, r = k ? 3000 : 5000;
  const j = await get(env, "https://overpass.private.coffee/api/interpreter", { method: "POST", headers: { "content-type": "application/x-www-form-urlencoded" }, body: "data=" + encodeURIComponent(`[out:json][timeout:8];nwr(around:${r},${la},${lo})${f};out center tags 60;`) });
  return arr(j.elements).map((e) => row(e.tags || {}, e.lat ?? e.center?.lat, e.lon ?? e.center?.lon));
}
async function nominatim(env, la, lo, tag, q) {
  const v = /^\w+[=~](\w+)/.exec(tag || ""), w = 0.075, h = 0.045;
  const j = await get(env, "https://nominatim.openstreetmap.org/search?" + new URLSearchParams({ q: v ? `[${v[1].replace(/_/g, " ")}]` : q, viewbox: [lo - w, la + h, lo + w, la - h].map((x) => x.toFixed(3)).join(","), bounded: "1", extratags: "1", addressdetails: "1", format: "jsonv2", limit: "20" }));
  return arr(j).filter((x) => ["shop", "amenity", "leisure", "tourism", "office", "craft"].includes(x.category)).map((x) => row({ ...(x.extratags || {}), [x.category]: x.type, "addr:street": x.address?.road, "addr:housenumber": x.address?.house_number }, x.lat, x.lon, x.name));
}
export async function shops(env, la, lo, words, take, places) {   // places = with where they are (src/vikno.js)
  const q = one(words, 60), a = +la.toFixed(3), o = +lo.toFixed(3); if (!q) return { ok: false, error: "what" };
  const tag = (KINDS.find(([r]) => r.test(q)) || [])[1] || "", key = new Request("https://error.blue/api/glo/shops-cache?" + new URLSearchParams({ a, o, q: tag || q.toLowerCase() })), hit = await caches.default.match(key); let l = null;
  if (hit) l = await hit.json();
  else {
    if (!(await take("h", 60, 400))) return { ok: false, error: "enough" };
    for (const way of tag ? [overpass, nominatim] : [nominatim, overpass]) { try { const x = await way(env, a, o, tag, q); if (!l || x.length) l = x; if (l.length) break; } catch (e) { console.log("glo shops", one(e && e.message, 80)); } }
    if (!l) return { ok: false, error: "busy" };
    await caches.default.put(key, new Response(JSON.stringify(l), { headers: { "content-type": "application/json", "cache-control": "public, max-age=43200" } }));
  }
  const seen = new Set(); return { ok: true, items: l.filter((x) => x.n || tag).map(({ la: y, lo: x, ...p }) => ({ ...p, ...(places ? { la: y, lo: x } : {}), m: metres(la, lo, y, x) })).sort((x, y) => x.m - y.m).filter((x) => { const k = x.n + x.s; if (x.n && seen.has(k)) return false; seen.add(k); return true; }).slice(0, places ? 30 : 10) };
}
