// error.online: the hut also opens without internet, with the last day that was here. And the message of the morning (src/glo_bell.js).
const C = "error.online", KEEP = ["./", "app.js?32", "slaap.js?3", "slaap.json?3", "home.js?7", "opk.js?1", "stand.js?11", "manifest.webmanifest", "icon-192.png"];
self.addEventListener("install", (e) => { self.skipWaiting(); e.waitUntil(caches.open(C).then((c) => c.addAll(KEEP)).catch(() => {})); });
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("fetch", (e) => {
  const u = new URL(e.request.url); if (e.request.method !== "GET" || u.origin !== location.origin || !u.pathname.startsWith("/error.online/")) return;
  // the newest from the network; what was here before when there is none. Files with a number behind the ? never change
  const own = u.pathname === "/error.online/" ? "./" : e.request;
  e.respondWith((async () => { const c = await caches.open(C), page = u.pathname === "/error.online/"; if (!page && u.search.length > 1) { const h = await c.match(e.request); if (h) return h; }
    try { const r = await fetch(e.request); if (r.ok && r.status === 200) { if (!page && u.search.length > 1) for (const k of await c.keys()) { const q = new URL(k.url); if (q.pathname === u.pathname && q.search !== u.search) c.delete(k); } c.put(own, r.clone()); } return r; }
    catch (x) { const h = await c.match(own); if (h) return h; throw x; } })());
});
self.addEventListener("push", (e) => { let d = {}; try { d = e.data.json(); } catch (x) {} e.waitUntil((async () => { if (d.tag === "harmen") try { await (await caches.open("error.online.live")).put("/x/klop", new Response(String(Date.now()))); } catch (x) {} await self.registration.showNotification(d.title || "Mini Glovia", { body: d.body || "", tag: d.tag || "hut", icon: "/error.online/icon-192.png", data: { url: d.url || "/error.online/" } }); })()); });
self.addEventListener("notificationclick", (e) => { e.notification.close(); e.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((l) => { for (const c of l) if (new URL(c.url).pathname.startsWith("/error.online")) return c.focus(); return self.clients.openWindow("/error.online/"); })); });
