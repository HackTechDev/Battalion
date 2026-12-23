// Plays the version for the browser and checks it. Started by run.sh:
// node web.js <directory of the page> [test...]

const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path');

const root = process.argv[2], wanted = process.argv.slice(3);
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm',
                '.json': 'application/json', '.webmanifest': 'application/manifest+json', '.png': 'image/png',
                '.mp3': 'audio/mpeg' };
const state = ['mode', 'monster', 'moved', 'difficulty', 'gamemode', 'own', 'keys', 'menu', 'editing', 'heading',
               'counter', 'width', 'height', 'drive', 'replay', 'broken'];
const SPACE = ' ';

let failures = 0;

class Player {
    constructor(name, page) { this.name = name; this.page = page; this.errors = []; this.failed = 0; }

    // the page is ready when the game has begun its steps
    async open(url = '', site = address) {
        this.page.on('pageerror', e => this.errors.push(e.message));
        await this.page.goto(site + '/index.html' + url);
        await this.until(async () => (await this.get('counter')) > 5, 'the game starts');
        return this;
    }
    get(name) {
        return this.page.evaluate(i => window.Module && Module._webState && window.canvas ? Module._webState(i) : -1,
                                  state.indexOf(name)).catch(() => -1);
    }
    wait(ms) { return this.page.waitForTimeout(ms); }
    async key(k, ms = 90) { await this.page.keyboard.press(k, { delay: ms }); await this.wait(120); }
    check(ok, what) {
        if (!ok) { failures++; this.failed++; console.log(`ÉCHEC ${this.name} : ${what}`); }
        return ok;
    }
    async is(name, wantedValue) {
        const v = await this.get(name);
        this.check(v === wantedValue, `${name} = ${v}, attendu ${wantedValue}`);
    }
    async until(test, what, ms = 20000) {
        const end = Date.now() + ms;
        while (Date.now() < end) { if (await test()) return true; await this.wait(100); }
        return this.check(false, `délai dépassé : ${what}`);
    }
    // the browser has written this file as the game sees it
    kept(file) {
        return this.page.evaluate(file => new Promise(done => {
            if (!FS.analyzePath(file).exists) return done(false);
            const open = indexedDB.open('/home/web_user');
            open.onerror = () => done(false);
            open.onsuccess = () => {
                const get = open.result.transaction('FILE_DATA').objectStore('FILE_DATA').get(file);
                get.onerror = () => done(false);
                get.onsuccess = () => {
                    open.result.close();
                    done(!!get.result && String(get.result.contents) === String(FS.readFile(file)));
                };
            };
        }), file);
    }
    // how colored, or how bright, the bottom of the image is, where there is no text
    async saturation(light = false) {
        const png = await this.page.screenshot();
        return this.page.evaluate(async ([b64, light]) => {
            const image = await createImageBitmap(await (await fetch('data:image/png;base64,' + b64)).blob());
            const c = new OffscreenCanvas(160, 100).getContext('2d');
            c.drawImage(image, 0, 0, 160, 100);
            const d = c.getImageData(0, 70, 30, 30).data;
            let sum = 0;
            for (let i = 0; i < d.length; i += 4) sum += Math.max(d[i], d[i + 1], d[i + 2]) - (light ? 0 : Math.min(d[i], d[i + 1], d[i + 2]));
            return Math.round(sum / 900);
        }, [png.toString('base64'), light]);
    }
    // number of different colors in the image
    async colors() {
        const png = await this.page.screenshot();
        return this.page.evaluate(async b64 => {
            const image = await createImageBitmap(await (await fetch('data:image/png;base64,' + b64)).blob());
            const c = new OffscreenCanvas(160, 100).getContext('2d');
            c.drawImage(image, 0, 0, 160, 100);
            const d = c.getImageData(0, 0, 160, 100).data, seen = new Set();
            for (let i = 0; i < d.length; i += 4) seen.add((d[i] >> 3) << 10 | (d[i + 1] >> 3) << 5 | d[i + 2] >> 3);
            return seen.size;
        }, png.toString('base64'));
    }
}

const tests = {
    async image(p) {
        await p.open();
        p.check(await p.colors() > 60, 'l’image est presque unie');
        await p.page.setViewportSize({ width: 700, height: 500 });
        await p.until(async () => (await p.get('width')) === 700 && (await p.get('height')) === 500, 'nouvelle taille');
    },

    async game(p) {
        await p.open();
        await p.key(SPACE);
        await p.is('menu', 1);
        await p.key('6');
        await p.is('mode', 1);
        await p.is('monster', 0);
        await p.page.keyboard.down('ArrowUp');
        await p.until(async () => (await p.get('moved')) > 0.5, 'le monstre avance');
        await p.page.evaluate(() => window.dispatchEvent(new Event('blur')));
        await p.is('keys', 0);
        await p.page.keyboard.up('ArrowUp');
        await p.key('Escape');
        await p.is('mode', 1);
    },

    async mouse(p) {
        await p.open();
        await p.key(SPACE);
        await p.key('o');
        await p.page.mouse.click(585, 328);
        await p.wait(300);
        await p.key('Escape');
        await p.key('6');
        await p.page.mouse.click(480, 300);
        await p.until(() => p.page.evaluate(() => !!document.pointerLockElement), 'verrouillage de la souris');
        const before = await p.get('heading');
        for (let i = 0; i < 12; i++) { await p.page.mouse.move(480 + 20 * i, 300); await p.wait(40); }
        p.check(await p.get('heading') !== before, 'la souris ne tourne pas le monstre');
    },

    // the three visual styles, which read the image and draw it again
    async style(p) {
        await p.open();
        await p.key(SPACE);
        await p.key('o');
        await p.key('ArrowUp');
        await p.key('ArrowUp');
        const colored = await p.saturation();
        for (const name of ['comic', 'film', 'neon']) {
            await p.key('ArrowRight');
            await p.key('Escape');
            await p.wait(300);
            if (process.env.STYLE_PICTURE) await p.page.screenshot({ path: process.env.STYLE_PICTURE + name + '.png' });
            const now = await p.saturation(), light = await p.saturation(true);
            p.check(light > (name === 'neon' ? 20 : 45), `${name} : l’image est noire (${light})`);
            if (name === 'film') p.check(now < colored / 2, `le vieux film est en couleurs (${now}, ${colored})`);
            await p.key('o');
        }
    },

    async saves(p) {
        await p.open();
        await p.key(SPACE);
        const hard = await p.get('difficulty');
        await p.key('e');
        for (let i = 0; i < 12 && await p.get('gamemode') !== 5; i++) await p.key('b');
        await p.key('v');
        await p.is('editing', 1);
        const buildings = await p.get('own');
        await p.page.mouse.move(300, 440);
        await p.page.mouse.down();
        await p.page.mouse.move(420, 440, { steps: 8 });
        await p.page.mouse.up();
        await p.until(async () => (await p.get('own')) > buildings, 'la souris dessine');
        await p.key('Escape');
        await p.until(() => p.kept('/home/web_user/.local/share/battalion/battalion_city'), 'le navigateur garde la ville');
        const page = await p.page.context().newPage(), old = p.page;
        p.page = page;
        await old.close();
        await p.open();
        p.check(await p.get('difficulty') === (hard + 1) % 3, 'la difficulté est oubliée');
        await p.is('gamemode', 5);
        await p.key(SPACE);
        await p.key('v');
        p.check(await p.get('own') > buildings, 'la ville dessinée est oubliée');
    },

    // a city drawn here, opened by somebody else
    async link(p) {
        const context = p.page.context();
        await context.grantPermissions(['clipboard-read', 'clipboard-write']);
        await p.open();
        await p.key(SPACE);
        for (let i = 0; i < 12 && await p.get('gamemode') !== 5; i++) await p.key('b');
        await p.key('v');
        await p.key('r');
        for (const letter of 'Ma-v.1 #') await p.key(letter, 30);
        await p.key('Enter');
        await p.key('h');
        for (const letter of 'Un & deux.') await p.key(letter === ' ' ? SPACE : letter, 30);
        await p.key('Enter');
        // the scenario: hold out, two minutes
        for (const letter of 'odd') await p.key(letter, 30);
        await p.page.mouse.move(300, 440);
        await p.page.mouse.down();
        await p.page.mouse.move(420, 440, { steps: 8 });
        await p.page.mouse.up();
        await p.wait(200);
        const buildings = await p.get('own');
        await p.key('e');
        await p.wait(300);
        const link = await p.page.evaluate(() => navigator.clipboard.readText());
        p.check(link.length < 600 && /#city=[0-9A-Za-z.%&-]+$/.test(link), 'le lien : ' + link);
        const city = page => page.evaluate(() => FS.readdir('/home/web_user/.local/share/battalion/cities')
            .filter(f => f.endsWith('.city')).map(f => FS.readFile('/home/web_user/.local/share/battalion/cities/' + f, { encoding: 'utf8' }))[0]);
        const drawn = await city(p.page);
        const other = await p.page.context().browser().newContext({ viewport: { width: 960, height: 600 } });
        const old = p.page;
        p.page = await other.newPage();
        await p.open('#city=' + link.split('#city=')[1]);
        await old.close();
        await p.is('menu', 1);
        await p.is('gamemode', 5);
        await p.is('own', buildings);
        const got = await p.page.evaluate(() => FS.readFile('/home/web_user/.local/share/battalion/battalion_city6', { encoding: 'utf8' }));
        p.check(got === drawn, 'la ville reçue est différente');
        p.check(/\n@1 2 0\n$/.test(got), 'le scénario est perdu');
        p.check(!(await p.page.evaluate(() => location.hash)), 'le lien reste dans l’adresse');
        await p.key('6');
        await p.is('mode', 1);
        // what is not a city changes nothing
        await p.page.goto('about:blank');
        await p.open('#city=9.%E0.zz');
        await p.is('menu', 0);
        await other.close();
    },

    // from a browser to another one, and to the tar of a computer
    async transfer(p) {
        await p.open();
        await p.key(SPACE);
        await p.key('e');
        const hard = await p.get('difficulty');
        for (let i = 0; i < 3; i++) await p.key('b');
        const type = await p.get('gamemode');
        await p.page.click('#disk');
        if (process.env.SAVES_PICTURE) await p.page.screenshot({ path: process.env.SAVES_PICTURE });
        const [file] = await Promise.all([p.page.waitForEvent('download'), p.page.click('#savesout')]);
        const tar = await file.path();
        const names = require('child_process').execFileSync('tar', ['tf', tar], { encoding: 'utf8' }).trim().split('\n');
        p.check(names.some(n => n.startsWith('.config/battalion/')) && names.every(n => /^\.(config|local)\//.test(n)), 'fichiers : ' + names);
        await p.page.keyboard.press('Enter');
        await p.key('Escape');
        p.check(!await p.page.evaluate(() => document.getElementById('saves').open), 'la boîte reste ouverte');
        const other = await p.page.context().browser().newContext({ viewport: { width: 960, height: 600 } }), old = p.page;
        p.page = await other.newPage();
        await old.close();
        await p.open();
        p.check(await p.get('gamemode') !== type, 'le second navigateur connaît déjà le mode');
        const said = [];
        p.page.on('dialog', d => { said.push(d.type()); d.accept(); });
        await p.page.setInputFiles('#savesfile', { name: 'x.tar', mimeType: 'application/x-tar', buffer: Buffer.alloc(2048, 65) });
        await p.until(() => said.length === 1, 'un mauvais fichier est refusé');
        p.check(said[0] === 'alert', 'un mauvais fichier est accepté');
        // made by a computer
        const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'battalion-')), again = path.join(dir, 'again.tar');
        require('child_process').execFileSync('tar', ['xf', tar, '-C', dir]);
        require('child_process').execFileSync('tar', ['cf', again, '-C', dir, '.config', '.local']);
        await p.page.setInputFiles('#savesfile', again);
        await p.until(async () => (await p.get('gamemode')) === type, 'le mode est importé');
        p.check(await p.get('difficulty') === hard, 'la difficulté n’est pas importée');
        p.check(said[1] === 'confirm', 'sans demander');
        fs.rmSync(dir, { recursive: true });
        await other.close();
    },

    // a replay received from somebody, sent again, then kept as a video. If the format has changed,
    // sample.film is the file which tests/run.sh --keep film leaves in its directory films/
    async film(p) {
        await p.open();
        p.page.on('dialog', d => d.accept());
        await p.key(SPACE);
        await p.page.setInputFiles('#savesfile', path.join(__dirname, 'sample.film'));
        await p.until(() => p.page.evaluate(() => FS.analyzePath('/home/web_user/.local/share/battalion/films/sample.film').exists), 'le fichier est gardé');
        await p.key('Shift+W');
        await p.key('Enter');
        await p.until(async () => (await p.get('replay')) > 10, 'la rediffusion commence');
        const [file] = await Promise.all([p.page.waitForEvent('download'), p.key('e')]);
        const same = fs.readFileSync(await file.path(), 'utf8') === fs.readFileSync(path.join(__dirname, 'sample.film'), 'utf8');
        p.check(same && /^\d+-\d+-googelon\.film$/.test(file.suggestedFilename()), 'fichier exporté : ' + file.suggestedFilename());
        await p.key('m');
        await p.wait(2500);
        const [video] = await Promise.all([p.page.waitForEvent('download'), p.key('m')]);
        const head = fs.readFileSync(await video.path());
        p.check(head.length > 20000 && (head.readUInt32BE(0) === 0x1a45dfa3 || head.toString('latin1', 4, 8) === 'ftyp'),
                `vidéo : ${video.suggestedFilename()}, ${head.length} octets`);
        if (process.env.FILM_VIDEO) fs.copyFileSync(await video.path(), process.env.FILM_VIDEO);
        for (let i = 0; i < 2; i++) await p.key('v');
        await p.until(async () => (await p.get('replay')) === 0, 'la rediffusion finit');
        if (process.env.FILM_VIDEO) console.log('step: ' + await p.get('replay'));
        if (process.env.FILM_VIDEO) console.log('step broken: ' + await p.get('broken'));
    },

    async sound(p) {
        await p.page.addInitScript(() => {
            window.Sound = { starts: 0 };
            const Context = window.AudioContext;
            window.AudioContext = class extends Context { constructor(...a) { super(...a); Sound.context = this; } };
            const connect = AudioNode.prototype.connect;
            AudioNode.prototype.connect = function (to, ...rest) {
                if (to instanceof AudioDestinationNode) {
                    Sound.meter = this.context.createAnalyser();
                    Sound.meter.fftSize = 32768;
                    connect.call(this, Sound.meter);
                }
                return connect.call(this, to, ...rest);
            };
            const start = AudioBufferSourceNode.prototype.start;
            AudioBufferSourceNode.prototype.start = function (...a) { Sound.starts++; return start.apply(this, a); };
            Sound.level = () => {
                const d = new Float32Array(32768);
                Sound.meter.getFloatTimeDomainData(d);
                return Math.max(...d.map(Math.abs));
            };
        });
        await p.open();
        const run = f => p.page.evaluate(f);
        const hide = hidden => p.page.evaluate(h => {
            Object.defineProperty(document, 'hidden', { value: h, configurable: true });
            Object.defineProperty(document, 'visibilityState', { value: h ? 'hidden' : 'visible', configurable: true });
            document.dispatchEvent(new Event('visibilitychange'));
        }, hidden);
        // as in a browser which waits for the first key
        await run(() => Sound.context.suspend());
        await p.wait(1500);
        const starts = await run(() => Sound.starts);
        await p.key(SPACE);
        await p.until(() => run(() => Sound.context.state === 'running'), 'le son commence');
        p.check(await run(() => Sound.starts) - starts < 12, 'des sons se sont accumulés avant la première touche');
        await p.key('6');
        await p.page.keyboard.down('x');
        await p.wait(1500);
        const level = await run(() => Sound.level());
        await p.page.keyboard.up('x');
        p.check(level > 0.02, 'aucun son');
        p.check(level < 1, `le son sature (${level.toFixed(2)})`);
        await hide(true);
        await p.until(() => run(() => Sound.context.state === 'suspended'), 'silence quand la page est cachée');
        await hide(false);
        await p.until(() => run(() => Sound.context.state === 'running'), 'le son revient');
    },

    // the music which the page has decoded is the one of the game
    async music(p) {
        await p.open();
        const dir = path.join(__dirname, '../../battalion.data/music');
        // the place of the samples in a WAV file, whose header may be longer
        const samples = b => {
            const i = b.indexOf('data', 12) + 8;
            return new Int16Array(new Uint8Array(b.subarray(i, i + b.readUInt32LE(i - 4))).buffer);
        };
        for (const name of fs.readdirSync(dir).filter(f => f.endsWith('.wav'))) {
            const got = Buffer.from(await p.page.evaluate(f => {
                const d = FS.analyzePath(f).exists ? FS.readFile(f) : [];
                let s = '';
                for (let i = 0; i < d.length; i += 32768) s += String.fromCharCode(...d.subarray(i, i + 32768));
                return btoa(s);
            }, '/battalion.data/music/' + name), 'base64');
            if (!p.check(got.length > 44, 'pas de musique : ' + name)) continue;
            const old = fs.readFileSync(path.join(dir, name)), a = samples(old), b = samples(got);
            let power = 0, error = 0;
            for (let i = 0; i < a.length; i++) { power += a[i] ** 2; error += (a[i] - (b[i] || 0)) ** 2; }
            p.check(old.readUInt32LE(24) === got.readUInt32LE(24) && old[22] === got[22], 'format de ' + name);
            p.check(a.length === b.length, `durée de ${name} : ${b.length} au lieu de ${a.length}`);
            p.check(10 * Math.log10(power / error) > 12, `${name} est abîmé (${(10 * Math.log10(power / error)).toFixed(1)} dB)`);
        }
    },

    async pad(p) {
        await p.page.addInitScript(() => {
            window.Pad = null;
            navigator.getGamepads = () => [Pad];
            window.press = (buttons, x = 0, y = 0) => {
                Pad = { id: 'test', index: 0, connected: true, mapping: 'standard', timestamp: performance.now(),
                        axes: [x, y, 0, 0], buttons: Array.from({ length: 17 }, (_, i) =>
                            ({ pressed: buttons.includes(i), touched: false, value: +buttons.includes(i) })) };
            };
        });
        await p.open();
        const press = async (...a) => { await p.page.evaluate(a => press(...a), a); await p.wait(200); };
        const tap = async button => { await press([button]); await press([]); };
        await press([]);
        await tap(0);
        await p.is('menu', 1);
        await tap(13);
        await tap(0);
        await p.is('mode', 1);
        await p.is('monster', 10);     // Kongar, just under Googelon
        await press([0], 0, -1);
        await p.until(async () => (await p.get('moved')) > 0.3, 'la manette fait avancer');
        await p.page.evaluate(() => { Pad = null; });
        await p.wait(300);
        await p.is('keys', 0);
    },

    // a phone: the menu with the finger, then the stick and the buttons
    async touch(p) {
        await p.open();
        const visible = what => p.page.isVisible(what);
        p.check(!await visible('#stick'), 'les commandes sont là avant le jeu');
        await p.page.touchscreen.tap(390, 180);
        await p.wait(300);
        await p.is('menu', 1);
        // the first one shows a monster, the second one takes it
        await p.page.touchscreen.tap(270, 188);
        await p.wait(300);
        await p.is('mode', 0);
        await p.page.touchscreen.tap(270, 188);
        await p.until(async () => (await p.get('mode')) === 1, 'un monstre est choisi du doigt');
        await p.until(() => visible('#stick'), 'les commandes apparaissent');
        const fingers = await p.page.context().newCDPSession(p.page);
        const touch = (type, ...points) => fingers.send('Input.dispatchTouchEvent',
            { type, touchPoints: points.map(([x, y], id) => ({ x, y, id })) });
        const box = await p.page.locator('#stick').boundingBox(), fire = await p.page.getByText('Tir').boundingBox();
        const x = box.x + box.width / 2, y = box.y + box.height / 2;
        await touch('touchStart', [x, y]);
        await touch('touchMove', [x, y - 60]);
        await touch('touchStart', [x, y - 60], [fire.x + 20, fire.y + 20]);
        await p.until(async () => (await p.get('moved')) > 0.3, 'le doigt fait avancer');
        await p.is('keys', 512 | 16);
        await p.page.screenshot({ path: process.env.TOUCH_PICTURE || path.join(require('os').tmpdir(), 'battalion-touch.png') });
        await touch('touchEnd');
        await p.until(async () => (await p.get('keys')) === 0, 'plus rien n’est tenu');
        await p.page.getByText('Pause').tap();
        await p.until(async () => (await p.get('drive')) === 2, 'la pause');
        await p.until(async () => !await visible('#stick'), 'le stick disparaît pendant la pause');
        await p.page.getByText('Pause').tap();
        await p.until(async () => (await p.get('drive')) === 1, 'la fin de la pause');
    },

    async capture(p) {
        await p.open();
        const [file] = await Promise.all([p.page.waitForEvent('download', { timeout: 15000 }), p.key('F2')]);
        const data = fs.readFileSync(await file.path());
        p.check(/^battalion-.*\.png$/.test(file.suggestedFilename()), 'nom du fichier : ' + file.suggestedFilename());
        p.check(data.readUInt32BE(16) === 960 && data.readUInt32BE(20) === 600, 'taille de l’image');
        const colors = await p.page.evaluate(async b64 => {
            const image = await createImageBitmap(await (await fetch('data:image/png;base64,' + b64)).blob());
            const c = new OffscreenCanvas(960, 600).getContext('2d');
            c.drawImage(image, 0, 0);
            return new Set(new Uint32Array(c.getImageData(0, 0, 960, 600).data.buffer)).size;
        }, data.toString('base64'));
        p.check(colors > 60, 'la capture est presque unie');
    },

    // its own server, which stops: the page must then come from the browser
    async offline(p) {
        const server = await serve(), site = addressOf(server);
        await p.open('', site);
        await p.until(() => p.page.evaluate(() => navigator.serviceWorker.getRegistration().then(r => !!(r && r.active))), 'le jeu est gardé');
        const cdp = await p.page.context().newCDPSession(p.page);
        const { installabilityErrors: wrong } = await cdp.send('Page.getInstallabilityErrors');
        p.check(wrong.length === 0, 'le jeu ne peut pas s’installer : ' + wrong.map(e => e.errorId));
        server.closeAllConnections();
        await new Promise(done => server.close(done));
        const old = p.page;
        p.page = await old.context().newPage();
        await old.close();
        await p.open('?x=1', site);
        p.check(await p.colors() > 60, 'sans connexion, l’image est presque unie');
    },

    async page(p) {
        await p.open();
        const kept = await p.page.evaluate(() => [['F5', 116], ['F11', 122], ['a', 65]].map(([key, keyCode]) => {
            const e = new KeyboardEvent('keydown', { key, keyCode, bubbles: true, cancelable: true });
            document.getElementById('canvas').dispatchEvent(e);
            return e.defaultPrevented;
        }));
        p.check(!kept[0] && !kept[1] && kept[2], 'les touches de fonction sont prises au navigateur');
        await p.page.click('#full');
        await p.until(() => p.page.evaluate(() => !!document.fullscreenElement), 'plein écran');
        p.check(await p.page.evaluate(() => document.activeElement.id) === 'canvas', 'le clavier n’est plus au jeu');
    },
};

let address;

function serve() {
    const server = http.createServer((request, answer) => {
        const file = path.join(root, path.normalize(decodeURIComponent(request.url.split('?')[0]).replace(/\/$/, '/index.html')));
        fs.readFile(file, (error, data) => {
            answer.writeHead(error ? 404 : 200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
            answer.end(error ? '' : data);
        });
    });
    return new Promise(done => server.listen(0, '127.0.0.1', () => done(server)));
}
const addressOf = server => 'http://127.0.0.1:' + server.address().port;

(async () => {
    const server = await serve();
    address = addressOf(server);

    const browser = await chromium.launch({ ignoreDefaultArgs: ['--mute-audio'],
        args: ['--enable-unsafe-swiftshader', '--use-gl=angle', '--use-angle=swiftshader'] });
    const names = wanted.length ? wanted : Object.keys(tests);

    // two at a time: there is no graphics card, and each one draws all the time
    const next = async () => {
        for (let name; (name = names.shift());) {
            if (!tests[name]) { failures++; console.log(`ÉCHEC essai inconnu : ${name}`); continue; }
            const start = Date.now();
            const context = await browser.newContext(name === 'touch' ?
                { viewport: { width: 780, height: 360 }, hasTouch: true, isMobile: true, locale: 'fr-FR' } :
                { viewport: { width: 960, height: 600 }, locale: 'fr-FR' });
            const player = new Player(name, await context.newPage());
            try { await tests[name](player); } catch (e) { player.check(false, e.message.split('\n')[0]); }
            player.check(player.errors.length === 0, 'erreur de la page : ' + player.errors[0]);
            await context.close();
            if (!player.failed) console.log(`ok    ${name} (${((Date.now() - start) / 1000).toFixed(0)} s)`);
        }
    };
    await Promise.all([next(), next()]);
    await browser.close();
    server.close();
    if (!failures) console.log('Tous les essais ont réussi.');
    process.exit(failures ? 1 : 0);
})();
