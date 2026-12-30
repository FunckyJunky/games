// The Workshop's notifications (src/kast.js). It keeps no pages: the kast is always fetched fresh.
self.addEventListener("install", () => self.skipWaiting());
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("push", (e) => {
  let d = {}; try { d = e.data.json(); } catch { d = {}; }
  e.waitUntil(self.registration.showNotification(d.title || "Workshop", { body: d.body || "Er is iets nieuws.", icon: "/kast/icon.png", badge: "/kast/icon.png", data: { url: "/kast/" } }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => {
    const c = l.find((x) => new URL(x.url).pathname.startsWith("/kast/"));
    return c ? c.focus().then((w) => (w || c).postMessage("nieuws")) : self.clients.openWindow("/kast/");
  }));
});
