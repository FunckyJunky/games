/* MICRO.OCO's notifications (src/micro.js). Nothing is kept: the page always comes from the network. */
self.addEventListener("install", () => self.skipWaiting());
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("push", (e) => {
  let d = {};
  try { d = e.data.json(); } catch (x) {}
  e.waitUntil(self.registration.showNotification(d.title || "micro.oco", { body: d.body || "", tag: d.tag || "oco", renotify: true, icon: "/micro.oco/icon-192.png", data: { url: d.url || "/micro.oco/" } }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  const url = (e.notification.data && e.notification.data.url) || "/micro.oco/";
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => {
    for (const c of l) if (new URL(c.url).pathname.startsWith("/micro.oco")) { c.postMessage({ open: "log" }); return c.focus(); }
    return self.clients.openWindow(url);
  }));
});
