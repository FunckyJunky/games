/* Glovia's notifications (src/glo_bell.js). Nothing is kept: the page always comes from the network. */
self.addEventListener("install", () => self.skipWaiting());
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("push", (e) => {
  let d = {}; try { d = e.data.json(); } catch (x) {}
  e.waitUntil(self.registration.showNotification(d.title || "Glovia", { body: d.body || "", tag: d.tag || "glo", renotify: true, icon: "/other/glovia/icon-192.png", data: { url: d.url || "/other/glovia/", text: d.body || "" } }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close(); const d = e.notification.data || {};
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => {
    for (const c of l) if (new URL(c.url).pathname.startsWith("/other/glovia")) { c.postMessage({ hi: d.text }); return c.focus(); }
    return self.clients.openWindow(d.url);
  }));
});
