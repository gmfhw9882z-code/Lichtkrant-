// Seinpost: bewaart alleen het app-skelet (offline openen). Meldingen worden nooit gecachet.
const NAAM = "seinpost-v6";
const SKELET = ["./", "index.html", "manifest.webmanifest", "icon.svg", "icon-192.png", "icon-512.png", "icon-180.png"];
self.addEventListener("install", (e) => { e.waitUntil(caches.open(NAAM).then((c) => c.addAll(SKELET)).then(() => self.skipWaiting())); });
self.addEventListener("activate", (e) => { e.waitUntil(caches.keys().then((k) => Promise.all(k.filter((n) => n !== NAAM).map((n) => caches.delete(n)))).then(() => self.clients.claim())); });
self.addEventListener("fetch", (e) => {
  const u = new URL(e.request.url);
  if (e.request.method !== "GET" || u.origin !== location.origin || /feed\.xml|spotify\.html|nieuws\.json|waarschuwingen\.json|lifeliner\.json|widget\/|^\/api\//.test(u.pathname)) return;  // alleen eigen skelet
  e.respondWith(fetch(e.request).then((r) => { if (r.ok) { const k = r.clone(); caches.open(NAAM).then((c) => c.put(e.request, k)); } return r; }).catch(() => caches.match(e.request).then((r) => r || caches.match("index.html"))));
});
self.addEventListener("notificationclick", (e) => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type: "window" }).then((l) => (l.length ? l[0].focus() : self.clients.openWindow("./"))));
});
