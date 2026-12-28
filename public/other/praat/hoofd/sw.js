// notifications for Praat hoofdapp; nothing is cached
self.addEventListener("push", (e) => {
  let d = {}; try { d = e.data.json(); } catch (x) {}
  e.waitUntil(self.registration.showNotification(d.title || "Nieuw bericht", { body: d.body || "", tag: d.tag || "praat", renotify: true, icon: "/other/praat/icon-192.png" }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => { const c = l.find((x) => new URL(x.url).pathname.startsWith("/other/praat/hoofd/")); return c ? c.focus() : self.clients.openWindow("/other/praat/hoofd/"); }));
});
