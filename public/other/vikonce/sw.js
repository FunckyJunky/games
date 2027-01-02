// notifications for Віконце; nothing is cached. While it is open and in sight the window shows it itself.
const at = "/other/vikonce/", mine = (c) => new URL(c.url).pathname === at;
self.addEventListener("push", (e) => { let d = {}; try { d = e.data.json(); } catch (x) {}
  e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => { l.filter(mine).forEach((c) => c.postMessage("new")); return self.registration.showNotification(d.title || "Віконце", { body: d.body || "", tag: d.tag || "vikno", renotify: true, icon: at + "icon-192.png" }); })); });
self.addEventListener("notificationclick", (e) => { e.notification.close(); e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => { const c = l.find(mine); return c ? c.focus() : self.clients.openWindow(at); })); });
