// Added to the page by "make web": what the game writes in the home directory
// (scores, settings, campaign, city of the player) is kept by the browser.

// the loading of the data is already in this list
Module.preRun = [].concat(Module.preRun || [], function () {
    FS.mount(IDBFS, { autoPersist: true }, '/home/web_user');
    addRunDependency('saves');
    FS.syncfs(true, function (error) {
        // the game can be played without them, in a private window for example
        if (error) console.warn('Nothing can be kept: ' + error);
        removeRunDependency('saves');
    });
});

// The music is five times smaller in MP3 files, which the browser itself can read:
// the game finds the WAV files which it knows. Without them, there is no music.
// the theme of each monster, then the others
var musicFiles = ['googelon', 'vapour', 'techs', 'flutter', 'mekagon', 'arachna', 'vermis', 'florax', 'kraken', 'hydrax', 'kongar', 'morphax', 'medusar', 'granitor'].map(function (name) { return 'theme_' + name; })
    .concat(['mbatt1', 'mbatt2', 'mbatt3', 'mbatt4', 'calm', 'tense']), musicDir = '/battalion.data/music/';

// a file without any tag begins with the header of its first frame
function mp3Rate(data) {
    return [44100, 48000, 32000][data[2] >> 2 & 3] / [4, 1, 2, 1][data[1] >> 3 & 3];
}

function wavOf(sound) {
    var channels = sound.numberOfChannels, size = 2 * channels * sound.length, wav = new DataView(new ArrayBuffer(44 + size)), c, i, from;
    [[0, 'RIFF'], [8, 'WAVEfmt '], [36, 'data']].forEach(function (word) {
        for (var i = 0; i < word[1].length; i++) wav.setUint8(word[0] + i, word[1].charCodeAt(i));
    });
    wav.setUint32(4, 36 + size, true);
    wav.setUint32(16, 16, true);
    wav.setUint16(20, 1, true);
    wav.setUint16(22, channels, true);
    wav.setUint32(24, sound.sampleRate, true);
    wav.setUint32(28, 2 * channels * sound.sampleRate, true);
    wav.setUint16(32, 2 * channels, true);
    wav.setUint16(34, 16, true);
    wav.setUint32(40, size, true);
    for (c = 0; c < channels; c++)
        for (from = sound.getChannelData(c), i = 0; i < from.length; i++)
            wav.setInt16(44 + 2 * (i * channels + c), Math.max(-32768, Math.min(32767, Math.round(from[i] * 32768))), true);
    return new Uint8Array(wav.buffer);
}

Module.preRun.push(function () {
    FS.mkdirTree(musicDir);
    musicFiles.forEach(function (name) {
        addRunDependency('music ' + name);
        fetch('music/' + name + '.mp3').then(function (answer) {
            if (!answer.ok) throw new Error(answer.status);
            return answer.arrayBuffer();
        }).then(function (data) {
            return new OfflineAudioContext(1, 1, mp3Rate(new Uint8Array(data, 0, 4))).decodeAudioData(data);
        }).then(function (sound) {
            FS.writeFile(musicDir + name + '.wav', wavOf(sound));
        }).catch(function (error) {
            console.warn('No music ' + name + ': ' + error);
        }).then(function () { removeRunDependency('music ' + name); });
    });
});

// Called by the game, see giveFile() in web.c: the browser downloads the file.
function giveFile(path, name) {
    giveBytes(FS.readFile(path), name);
}

function giveBytes(data, name) {
    var link = document.createElement('a');
    link.href = URL.createObjectURL(new Blob([data]));
    link.download = name;
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(function () { URL.revokeObjectURL(link.href); }, 10000);
}

// A city in an address: #city=sky.name.cells, where the cells are those of its
// file, without the ends of lines, and a number is for those which follow each
// other. What a message would cut or change is written X (nothing), W (water)
// and Z (road): see items[] in editor.c, which must not use these letters.
var CITYSIDE = 31, cityLetters = { '.': 'X', '~': 'W', '#': 'Z' }, linkLetters = { X: '.', W: '~', Z: '#' };

function cityToLink(text) {
    var lines = text.split('\n'), first = lines[0].match(/^(\d+) ?(.*)$/);
    var cells = lines.slice(1, CITYSIDE + 1).join('').replace(/\.+$/, '').replace(/(.)\1*/g, function (same, letter) {
        return (same.length > 1 ? same.length : '') + (cityLetters[letter] || letter);
    });
    // what follows the cells is the story
    return location.href.split('#')[0] + '#city=' + first[1] + '.' + encodeURIComponent(first[2]) + '.' + cells +
        (lines[CITYSIDE + 1] || lines[CITYSIDE + 2] ? '&' + encodeURIComponent(lines[CITYSIDE + 1]) : '') +
        // the scenario: three numbers after @
        (lines[CITYSIDE + 2] ? '&' + lines[CITYSIDE + 2].slice(1).replace(/ /g, '.') : '');
}

// null if it is not a city
function linkToCity(hash) {
    var halves = hash.split('&'), parts = halves[0].match(/^#city=(\d{1,3})\.(.*)\.((?:\d{0,3}[A-Za-z])*)$/), cells, name, story, rows = [], i;
    if (!parts) return null;
    try { name = decodeURIComponent(parts[2]); story = decodeURIComponent(halves[1] || ''); } catch (error) { return null; }
    cells = parts[3].replace(/(\d*)([A-Za-z])/g, function (all, count, letter) {
        return (linkLetters[letter] || letter).repeat(count === '' ? 1 : +count);
    }).slice(0, CITYSIDE * CITYSIDE).padEnd(CITYSIDE * CITYSIDE, '.');
    for (i = 0; i < CITYSIDE; i++) rows.push(cells.substr(i * CITYSIDE, CITYSIDE));
    var scenario = /^\d{1,2}\.\d{1,2}\.\d{1,2}$/.test(halves[2]) ? '@' + halves[2].replace(/\./g, ' ') + '\n' : '';
    return parts[1] + ' ' + name.replace(/[^ -~]/g, '').slice(0, 40) + '\n' + rows.join('\n') + '\n' + story.replace(/[^ -~]/g, '').slice(0, 140) + (story || scenario ? '\n' : '') + scenario;
}

Module.preRun.push(function () {
    var city = linkToCity(location.hash);
    if (city) FS.writeFile('/linked.city', city);
    // it is now one of the cities of the player: the next visit must not bring it again
    if (/^#city=/.test(location.hash)) history.replaceState(null, '', location.href.split('#')[0]);
});
window.addEventListener('hashchange', function () { if (linkToCity(location.hash)) location.reload(); });

// Called by the game, see web.c
function shareCity(path) {
    var link = cityToLink(FS.readFile(path, { encoding: 'utf8' }));
    function show() { prompt('Lien / Link:', link); }
    if (!navigator.clipboard) return show();
    navigator.clipboard.writeText(link).then(function () { Module._linkCopied(); }, show);
}

// All that is kept, in a tar file: on a computer, "tar xf file -C ~" puts it at
// the place where the other version of the game looks for it, and the opposite is
// "tar cf file -C ~ .config/battalion .local/share/battalion".
var HOMEDIR = '/home/web_user/', saveDirs = ['.config/battalion', '.local/share/battalion', '.local/share/battalion/cities', '.local/share/battalion/films'];
var saveName = /^(?:\.\/)?((?:\.config\/battalion|\.local\/share\/battalion(?:\/cities|\/films)?)\/[\w-][\w .-]*)$/;
var MAXSAVES = 8 << 20;

function listSaves() {
    var list = [];
    saveDirs.forEach(function (dir) {
        if (FS.analyzePath(HOMEDIR + dir).exists)
            FS.readdir(HOMEDIR + dir).forEach(function (name) {
                if (saveName.test(dir + '/' + name) && FS.isFile(FS.stat(HOMEDIR + dir + '/' + name).mode)) list.push(dir + '/' + name);
            });
    });
    return list;
}

function packSaves() {
    var parts = [], text = new TextEncoder();
    listSaves().forEach(function (name) {
        var data = FS.readFile(HOMEDIR + name), head = new Uint8Array(512), sum = 0;
        function put(place, value) { head.set(text.encode(value), place); }
        function octal(value, size) { return value.toString(8).padStart(size, '0'); }
        put(0, name);
        put(100, '0000644');
        put(108, '0000000');
        put(116, '0000000');
        put(124, octal(data.length, 11));
        put(136, octal(Math.floor(Date.now() / 1000), 11));
        put(148, '        ');
        put(156, '0');
        put(257, 'ustar');
        put(263, '00');
        head.forEach(function (byte) { sum += byte; });
        put(148, octal(sum, 6) + '\0 ');
        parts.push(head, data, new Uint8Array(-data.length & 511));
    });
    parts.push(new Uint8Array(1024));
    var all = new Uint8Array(parts.reduce(function (n, part) { return n + part.length; }, 0)), place = 0;
    parts.forEach(function (part) { all.set(part, place); place += part.length; });
    return all;
}

// only the files which the game writes, whatever else is in the archive
function unpackSaves(all) {
    var found = [], place = 0;
    function field(start, size) {
        return new TextDecoder().decode(all.subarray(place + start, place + start + size)).split('\0')[0].trim();
    }
    if (all.length > MAXSAVES) return found;
    while (place + 512 <= all.length && all[place]) {
        var name = field(0, 100).match(saveName), size = parseInt(field(124, 12), 8), type = field(156, 1);
        if (!(size >= 0) || place + 512 + size > all.length) return [];
        if (name && (type === '0' || type === '')) found.push({ name: name[1], data: all.slice(place + 512, place + 512 + size) });
        place += 512 + (size + 511 & ~511);
    }
    return found;
}

function replaceSaves(found) {
    // or the game would write what it still has in memory
    Module._stopWeb();
    listSaves().forEach(function (name) { FS.unlink(HOMEDIR + name); });
    found.forEach(function (file) {
        FS.mkdirTree(HOMEDIR + file.name.replace(/\/[^\/]*$/, ''));
        FS.writeFile(HOMEDIR + file.name, file.data);
    });
    FS.syncfs(false, function (error) {
        if (error) alert(error);
        location.reload();
    });
}

// A replay as a video: what the canvas shows and what is heard, until the next call
var recorder = null;

function recordVideo(on) {
    if (!on) {
        if (recorder && recorder.state !== 'inactive') recorder.stop();
        recorder = null;
        return;
    }
    if (!window.MediaRecorder || !Module.canvas.captureStream) return;
    var stream = Module.canvas.captureStream(30), parts = [], ears = null, sound = AL.currentCtx;
    if (sound) {
        ears = sound.audioCtx.createMediaStreamDestination();
        sound.gain.connect(ears);
        ears.stream.getAudioTracks().forEach(function (track) { stream.addTrack(track); });
    }
    var type = ['video/mp4', 'video/webm;codecs=vp9,opus', 'video/webm'].filter(function (t) { return MediaRecorder.isTypeSupported(t); })[0];
    recorder = new MediaRecorder(stream, { mimeType: type, videoBitsPerSecond: 5000000 });
    recorder.ondataavailable = function (event) { if (event.data.size) parts.push(event.data); };
    recorder.onstop = function () {
        if (ears) sound.gain.disconnect(ears);
        document.title = document.title.replace(/^\u25cf /, '');
        stream.getTracks().forEach(function (track) { track.stop(); });
        giveBytes(new Blob(parts, { type: type }), 'battalion.' + (type.indexOf('mp4') > 0 ? 'mp4' : 'webm'));
    };
    recorder.start(1000);
    document.title = '\u25cf ' + document.title;
}

// a replay received from somebody goes in the list of the game
function addFilm(name, data) {
    var dir = HOMEDIR + '.local/share/battalion/films';
    FS.mkdirTree(dir);
    FS.writeFile(dir + '/' + name.replace(/[^\w.-]/g, '-').replace(/^[.-]+/, '').slice(-55), data);
}

// the gamepad with a motor, or the phone when the fingers play
function vibratePage(strength, time) {
    if (touchPad.active) {
        if (navigator.vibrate) navigator.vibrate(Math.round(time * Math.max(0.3, strength)));
        return;
    }
    Array.from(navigator.getGamepads ? navigator.getGamepads() : []).forEach(function (pad) {
        if (pad && pad.vibrationActuator && pad.vibrationActuator.playEffect)
            pad.vibrationActuator.playEffect('dual-rumble', { duration: time, strongMagnitude: strength, weakMagnitude: strength * 0.6 }).catch(function () {});
    });
}

// used by the page only: the compiler would remove or rename them
window.giveBytes = giveBytes;
window.packSaves = packSaves;
window.unpackSaves = unpackSaves;
window.replaceSaves = replaceSaves;
window.addFilm = addFilm;
