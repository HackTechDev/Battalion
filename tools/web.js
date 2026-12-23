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

// Called by the game, see giveFile() in web.c: the browser downloads the file.
function giveFile(path, name) {
    var link = document.createElement('a');
    link.href = URL.createObjectURL(new Blob([FS.readFile(path)]));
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
    return location.href.split('#')[0] + '#city=' + first[1] + '.' + encodeURIComponent(first[2]) + '.' + cells;
}

// null if it is not a city
function linkToCity(hash) {
    var parts = hash.match(/^#city=(\d{1,3})\.(.*)\.((?:\d{0,3}[A-Za-z])*)$/), cells, name, rows = [], i;
    if (!parts) return null;
    try { name = decodeURIComponent(parts[2]); } catch (error) { return null; }
    cells = parts[3].replace(/(\d*)([A-Za-z])/g, function (all, count, letter) {
        return (linkLetters[letter] || letter).repeat(count === '' ? 1 : +count);
    }).slice(0, CITYSIDE * CITYSIDE).padEnd(CITYSIDE * CITYSIDE, '.');
    for (i = 0; i < CITYSIDE; i++) rows.push(cells.substr(i * CITYSIDE, CITYSIDE));
    return parts[1] + ' ' + name.replace(/[^ -~]/g, '').slice(0, 40) + '\n' + rows.join('\n') + '\n';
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
