// news.js: the NEWS app (public/cube/apps/news.js) and NEWS-CUBE (esp32/NewsCube) on error.blue.
// The daily paper itself is a plain file (public/news/today.json + public/news/days/), written each morning by a
// scheduled Claude task (esp32/NewsCube/DAILY.md). This file only adds what a cube can't get from a file: the weather.
//
//   GET /api/news/weather?lat=52.15&lon=12.85
//     -> {ok, at, tz, now: {t, f, c, w, d, p}, h0, t: [], p: [], r: [], c: [], w: [], d: [], days: [{d, hi, lo, c, p, r, w, sr, ss}]}
//        now: temperature, feels like, WMO weather code, wind km/h, day (1) or night (0), rain mm
//        h0: the first hour of the hourly arrays (local time, today 00:00), then one value an hour for 7 days:
//        t temperature, p chance of rain %, r rain in tenths of a mm, c weather code, w wind km/h, d day 1 / night 0
//        days: date, high, low, code, chance of rain %, rain mm, wind max km/h, sunrise, sunset (HH:MM)
//     From Open-Meteo (free, no key), kept 20 minutes per place (rounded to ~1 km) in Cloudflare's cache.

const OM = "https://api.open-meteo.com/v1/forecast";
const KEEP_S = 1200;

function json(data, status = 200, maxAge = 0) {
  return new Response(JSON.stringify(data), {
    status,
    headers: {
      "content-type": "application/json; charset=utf-8",
      "cache-control": maxAge ? `public, max-age=${maxAge}` : "no-store",
      "access-control-allow-origin": "*",
    },
  });
}

const r1 = (v) => (v == null || !Number.isFinite(+v) ? null : Math.round(v * 10) / 10);
const r0 = (v) => (v == null || !Number.isFinite(+v) ? null : Math.round(v));
const hm = (s) => (typeof s === "string" && s.length >= 16 ? s.slice(11, 16) : "");

// Open-Meteo's answer -> the small form the cube reads (about 6 KB for 7 days)
export function compactWeather(o) {
  const c = o.current || {}, h = o.hourly || {}, d = o.daily || {};
  const days = (d.time || []).map((day, i) => ({
    d: day,
    hi: r1(d.temperature_2m_max?.[i]), lo: r1(d.temperature_2m_min?.[i]),
    c: r0(d.weather_code?.[i]), p: r0(d.precipitation_probability_max?.[i]) ?? 0,
    r: r1(d.precipitation_sum?.[i]) ?? 0, w: r0(d.wind_speed_10m_max?.[i]),
    sr: hm(d.sunrise?.[i]), ss: hm(d.sunset?.[i]),
  }));
  return {
    ok: true,
    at: c.time || "",
    tz: o.timezone || "",
    now: { t: r1(c.temperature_2m), f: r1(c.apparent_temperature), c: r0(c.weather_code), w: r0(c.wind_speed_10m), d: c.is_day ?? 1, p: r1(c.precipitation) ?? 0 },
    h0: (h.time || [])[0] || "",
    t: (h.temperature_2m || []).map(r1),
    p: (h.precipitation_probability || []).map((v) => r0(v) ?? 0),
    r: (h.precipitation || []).map((v) => Math.round((+v || 0) * 10)),
    c: (h.weather_code || []).map(r0),
    w: (h.wind_speed_10m || []).map(r0),
    d: (h.is_day || []).map((v) => (v ? 1 : 0)),
    days,
  };
}

async function weather(url, ctx) {
  const lat = Number(url.searchParams.get("lat")), lon = Number(url.searchParams.get("lon"));
  if (!Number.isFinite(lat) || !Number.isFinite(lon) || Math.abs(lat) > 90 || Math.abs(lon) > 180) return json({ ok: false, error: "give lat and lon" }, 400);
  const la = lat.toFixed(2), lo = lon.toFixed(2);
  const key = new Request(`https://error.blue/api/news/weather?lat=${la}&lon=${lo}&v=1`);
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;
  const q = new URLSearchParams({
    latitude: la, longitude: lo, timezone: "auto", forecast_days: "7", wind_speed_unit: "kmh",
    current: "temperature_2m,apparent_temperature,weather_code,wind_speed_10m,is_day,precipitation",
    hourly: "temperature_2m,precipitation_probability,precipitation,weather_code,wind_speed_10m,is_day",
    daily: "weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum,sunrise,sunset,wind_speed_10m_max",
  });
  let o;
  try {
    const r = await fetch(`${OM}?${q}`, { headers: { "user-agent": "error.blue NEWS-CUBE" } });
    if (!r.ok) return json({ ok: false, error: `open-meteo ${r.status}` }, 502);
    o = await r.json();
  } catch (e) {
    return json({ ok: false, error: "open-meteo did not answer" }, 502);
  }
  const res = json(compactWeather(o), 200, KEEP_S);
  ctx?.waitUntil?.(cache.put(key, res.clone()));
  return res;
}

export async function handleNews(request, env, url, ctx) {
  if (url.pathname === "/api/news/weather") return weather(url, ctx);
  return json({ ok: false, error: "no such thing" }, 404);
}
