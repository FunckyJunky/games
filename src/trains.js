// trains.js: TRAINS (error.blue/trains), every NS train in the Netherlands live on a map.
//
//   GET /api/trains   -> {ok, at, n, trains:[{n, t, lat, lng, v, dir}], fields}
//                        or {ok:false, need:"key"} when there is no key, or {ok:false, error, status}
//      n = train number, t = train type as NS gives it (SPR, IC, ...), v = speed in km/h, dir = heading in degrees
//      (0 = north, clockwise), fields = the field names NS sent for one train (to spot a change in their format).
//
// The positions come from NS's Virtual Train API (https://apiportal.ns.nl, product "Ns-App", the key is free).
// The key: the one a viewer pastes in the page (sent as the X-NS-Key header, kept only in their browser), else the
// site's own secret NS_API_KEY (wrangler secret put NS_API_KEY). NS asks to respect their servers, so each key gets
// at most one call to NS every 10 s, shared by everyone through the edge cache.

const BASE = "https://gateway.apiportal.ns.nl/virtual-train-api/";
const PATHS = ["api/vehicle", "v1/vehicle", "api/v1/vehicle"]; // where the list of all trains lives; first one that answers wins
const TTL = 10;
let goodPath = null;

const json = (obj, status = 200, extra = {}) =>
  new Response(JSON.stringify(obj), { status, headers: { "Content-Type": "application/json; charset=utf-8", "Cache-Control": "no-store", ...extra } });

async function sha(text) {
  const buf = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text));
  return [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("").slice(0, 20);
}

const num = (v) => (typeof v === "number" ? v : parseFloat(v));

// NS has used a few shapes over the years; take the list of trains from whichever one comes back
function trainList(j) {
  const p = j && typeof j === "object" && "payload" in j ? j.payload : j;
  if (Array.isArray(p)) return p;
  for (const k of ["treinen", "trains", "vehicles", "voertuigen"]) if (p && Array.isArray(p[k])) return p[k];
  return [];
}

function tidy(list) {
  const out = [];
  for (const t of list) {
    if (!t || typeof t !== "object") continue;
    const lat = num(t.lat ?? t.latitude), lng = num(t.lng ?? t.lon ?? t.longitude);
    if (!isFinite(lat) || !isFinite(lng) || lat < 49 || lat > 55.5 || lng < 1.5 || lng > 11) continue;
    out.push({
      n: String(t.treinNummer ?? t.trainNumber ?? t.ritId ?? t.ritnummer ?? "").slice(0, 12),
      t: String(t.type ?? t.treinType ?? t.categorie ?? t.category ?? "").toUpperCase().slice(0, 10),
      lat: Math.round(lat * 1e5) / 1e5,
      lng: Math.round(lng * 1e5) / 1e5,
      v: Math.max(0, Math.round(num(t.snelheid ?? t.speed) || 0)),
      dir: Math.round(num(t.richting ?? t.heading ?? t.bearing) || 0),
    });
  }
  return out;
}

async function askNs(key) {
  const order = goodPath ? [goodPath, ...PATHS.filter((p) => p !== goodPath)] : PATHS;
  let last = { error: "NS did not answer", status: 502 };
  for (const p of order) {
    let r;
    try {
      r = await fetch(BASE + p, { headers: { "Ocp-Apim-Subscription-Key": key, Accept: "application/json" } });
    } catch (e) {
      last = { error: "could not reach NS", status: 502 };
      continue;
    }
    if (r.status === 401) return { error: "NS says this key is wrong (401)", status: 401 };
    if (r.status === 403) return { error: "this key has no access: subscribe it to the Ns-App product (403)", status: 403 };
    if (r.status === 429) return { error: "NS says: too many requests, wait a minute (429)", status: 429 };
    if (r.status === 404) { last = { error: "NS train-position API not found (404)", status: 404 }; continue; }
    if (!r.ok) { last = { error: "NS answered " + r.status, status: 502 }; continue; }
    let j;
    try { j = await r.json(); } catch (e) { last = { error: "NS sent something that is not JSON", status: 502 }; continue; }
    const raw = trainList(j);
    goodPath = p;
    return { ok: true, at: Date.now(), n: raw.length, trains: tidy(raw), fields: raw[0] && typeof raw[0] === "object" ? Object.keys(raw[0]).slice(0, 30) : [] };
  }
  return last;
}

export async function handleTrains(request, env, url) {
  if (url.pathname !== "/api/trains") return json({ error: "not found" }, 404);
  if (request.method !== "GET") return json({ error: "use GET" }, 405);

  const given = (request.headers.get("X-NS-Key") || "").trim();
  const key = /^[A-Za-z0-9]{16,64}$/.test(given) ? given : (env.NS_API_KEY || "").trim();
  if (!key) return json({ ok: false, need: "key", error: "no NS API key yet" });

  const cache = caches.default;
  const ck = new Request("https://error.blue/api/trains/edge/" + (await sha(key)));
  const hit = await cache.match(ck);
  if (hit) return json(await hit.json());

  const res = await askNs(key);
  if (res.ok) {
    await cache.put(ck, new Response(JSON.stringify(res), { headers: { "Content-Type": "application/json", "Cache-Control": "public, max-age=" + TTL } }));
    return json(res);
  }
  return json({ ok: false, error: res.error, status: res.status });
}
