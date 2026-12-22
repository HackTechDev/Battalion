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
