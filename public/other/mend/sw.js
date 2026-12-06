/* Mind, was Mend (error.blue/other/mend) as an installed web app.
   - opens without a connection: the page, icons and fonts are kept (never /api/mend: the cloud is always live)
   - the page always comes from the network first, so updates show straight away
   - shows the daily check-up reminder (src/mend.js mendCron) */
const CACHE = "mend-v5";
const SHELL = ["/other/mend/", "/other/mend/manifest.webmanifest", "/other/mend/icon-192.png", "/other/mend/icon-512.png", "/other/mend/icon-maskable-512.png", "/other/mend/apple-touch-icon.png"];
self.addEventListener("install", (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(SHELL)).then(() => self.skipWaiting()));
});
self.addEventListener("activate", (e) => {
  e.waitUntil(caches.keys().then((ks) => Promise.all(ks.filter((k) => k.startsWith("mend-") && k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim()));
});
self.addEventListener("fetch", (e) => {
  const req = e.request, u = new URL(req.url);
  if (req.method !== "GET") return;
  if (u.origin === location.origin) {
    if (!u.pathname.startsWith("/other/mend/")) return;
    if (u.pathname.endsWith(".m4a")) return;   // the music streams in pieces (range requests): straight from the network
    const key = req.mode === "navigate" ? "/other/mend/" : req;
    e.respondWith(
      fetch(req).then((r) => {
        if (r.ok && r.type === "basic") { const c = r.clone(); caches.open(CACHE).then((x) => x.put(key, c)); }
        return r;
      }).catch(() => caches.match(key, { ignoreSearch: true }).then((r) => r || Response.error()))
    );
    return;
  }
  // Google Fonts: kept once loaded, refreshed in the background
  if (u.hostname === "fonts.googleapis.com" || u.hostname === "fonts.gstatic.com") {
    e.respondWith(caches.match(req).then((hit) => {
      const net = fetch(req).then((r) => {
        if (r.ok || r.type === "opaque") { const c = r.clone(); caches.open(CACHE).then((x) => x.put(req, c)); }
        return r;
      }).catch(() => hit || Response.error());
      return hit || net;
    }));
  }
});
self.addEventListener("push", (e) => {
  let d = {};
  try { d = e.data ? e.data.json() : {}; } catch (err) { d = { body: e.data ? e.data.text() : "" }; }
  e.waitUntil(self.registration.showNotification(d.title || "Mind", {
    body: d.body || "Time for your check-up.",
    tag: d.tag || "mend-checkup",
    renotify: true,
    icon: "/other/mend/icon-192.png",
    data: { url: d.url || "/other/mend/#checkup" },
  }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  const url = (e.notification.data && e.notification.data.url) || "/other/mend/#checkup";
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((list) => {
    for (const c of list) if (new URL(c.url).pathname.startsWith("/other/mend/") && "focus" in c) return c.navigate ? c.navigate(url).then((w) => (w || c).focus()) : c.focus();
    return self.clients.openWindow(url);
  }));
});
