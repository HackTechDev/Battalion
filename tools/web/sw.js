// The game without any connection. The files come from the site when it answers,
// so that a new version is seen at once, and from here when it does not.
// "make web" writes the version, which changes with the files: they are then
// all kept again, together.

const version = 'battalion-VERSION';
const files = ['./', 'index.html', 'index.js', 'index.wasm', 'index.data', 'manifest.webmanifest', 'icon-192.png', 'icon-512.png',
    ...['mbatt1', 'mbatt2', 'mbatt3', 'mbatt4', 'calm', 'tense',
        ...'googelon vapour techs flutter mekagon arachna vermis florax kraken hydrax kongar morphax medusar granitor'.split(' ').map(name => 'theme_' + name)].map(name => 'music/' + name + '.mp3')];

self.addEventListener('install', event => event.waitUntil(
    // asks the site whether what the browser already has is still right
    caches.open(version).then(cache => cache.addAll(files.map(file => new Request(file, { cache: 'no-cache' }))))));

self.addEventListener('activate', event => event.waitUntil(
    caches.keys().then(names => Promise.all(names.filter(name => name.startsWith('battalion-') && name !== version)
        .map(name => caches.delete(name)))).then(() => self.clients.claim())));

self.addEventListener('fetch', event => {
    if (event.request.method !== 'GET' || new URL(event.request.url).origin !== location.origin) return;
    event.respondWith(fetch(event.request, { cache: 'no-cache' }).catch(error =>
        caches.open(version).then(cache => cache.match(event.request, { ignoreSearch: true })).then(kept => {
            if (kept) return kept;
            throw error;
        })));
});
