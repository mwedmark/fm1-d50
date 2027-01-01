// The librarian's service worker (build_web.py writes the version and the file list): every file of the page, d50banks.js and the
// emulator kept in a cache of this version, so the page installs as an app and works offline. Served from the cache first; a new
// build (another version) replaces the cache. Relative to where the page is served, so any base path works.
const VERSION = /*VERSION*/'dev';
const FILES = /*FILES*/[];
const CACHE = 'd50-librarian-' + VERSION;

self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(CACHE)
    .then((c) => c.addAll(FILES.map((f) => new Request(new URL(f, self.registration.scope), { cache: 'reload' }))))
    .then(() => self.skipWaiting()));
});
self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys()
    .then((ks) => Promise.all(ks.filter((k) => k.startsWith('d50-librarian-') && k !== CACHE).map((k) => caches.delete(k))))
    .then(() => self.clients.claim()));
});
self.addEventListener('fetch', (e) => {
  const req = e.request;
  if (req.method !== 'GET' || new URL(req.url).origin !== location.origin) return;
  e.respondWith((async () => {
    const c = await caches.open(CACHE), url = new URL(req.url);
    let hit = await c.match(req, { ignoreSearch: true });
    if (!hit && url.pathname.endsWith('/')) hit = await c.match(new URL('index.html', url), { ignoreSearch: true });
    if (hit) return hit;
    try {
      return await fetch(req);
    } catch (err) {
      const page = req.mode === 'navigate' && await c.match(new URL('index.html', self.registration.scope));
      if (page) return page;
      throw err;
    }
  })());
});
