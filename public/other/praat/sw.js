// notifications for Praat; nothing is cached. While the app is open and in sight it shows the envelope itself.
self.addEventListener("push", (e) => {
  let d = {}; try { d = e.data.json(); } catch (x) {}
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => {
    const open = l.find((c) => c.visibilityState === "visible" && new URL(c.url).pathname === "/other/praat/");
    if (open) return open.postMessage("new");
    return self.registration.showNotification(d.title || "Nieuw bericht", { body: d.body || "", tag: d.tag || "praat", renotify: true, vibrate: [200, 100, 200], icon: "/other/praat/icon-192.png" });
  }));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => { const c = l.find((x) => new URL(x.url).pathname === "/other/praat/"); return c ? c.focus() : self.clients.openWindow("/other/praat/"); }));
});
