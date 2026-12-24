/* Dawn drone (error.blue/dawn) as an installed web app: network first for the page, Three.js and fonts kept once loaded. */
const CACHE = "dawn-v1";
const SHELL = ["/dawn/", "/dawn/manifest.webmanifest", "/dawn/icon-192.png", "/dawn/icon-512.png", "/dawn/apple-touch-icon.png"];
self.addEventListener("install", (e) => e.waitUntil(caches.open(CACHE).then((c) => c.addAll(SHELL)).then(() => self.skipWaiting())));
self.addEventListener("activate", (e) => e.waitUntil(caches.keys().then((ks) => Promise.all(ks.filter((k) => k.startsWith("dawn-") && k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim())));
self.addEventListener("fetch", (e) => {
  const req = e.request, u = new URL(req.url);
  if (req.method !== "GET") return;
  const keep = (r, key) => { if (r.ok) { const c = r.clone(); caches.open(CACHE).then((x) => x.put(key, c)); } return r; };
  if (u.origin === location.origin) {
    if (!u.pathname.startsWith("/dawn/")) return;
    const key = req.mode === "navigate" ? "/dawn/" : req;
    e.respondWith(fetch(req).then((r) => keep(r, key)).catch(() => caches.match(key, { ignoreSearch: true }).then((r) => r || Response.error())));
  } else if ((u.hostname === "cdn.jsdelivr.net" && u.pathname.startsWith("/npm/three@")) || u.hostname.startsWith("fonts.g")) {
    e.respondWith(caches.match(req).then((hit) => hit || fetch(req).then((r) => keep(r, req))));
  }
});
