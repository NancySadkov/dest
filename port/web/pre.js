/* The browser build's drive C: (port/build_web.py --pre-js).
 *
 * The game's files are preloaded read-only under /assets/game.  The game plays from /game, an
 * IndexedDB volume, mounted and read back here before main() runs.  main() (port_sdl.c) then calls
 * Module.portInstallGame: at the first start the files are copied into the volume, at later starts
 * only the ones it lacks, so the configuration, the saved games and the high scores the game writes
 * there outlive the page (port_sdl.c writes the volume back after every file the game changes).
 */
(function () {
  function exists(path) {
    try {
      FS.stat(path);
      return true;
    } catch (e) {
      return false;
    }
  }

  function copy_missing(src, dst) {
    if (!exists(dst))
      FS.mkdir(dst);
    FS.readdir(src).forEach(function (name) {
      if (name === '.' || name === '..')
        return;
      var s = src + '/' + name, d = dst + '/' + name;
      if (FS.isDir(FS.stat(s).mode))
        copy_missing(s, d);
      else if (!exists(d))
        FS.writeFile(d, FS.readFile(s));
    });
  }

  Module.portInstallGame = function () {
    try {
      copy_missing('/assets/game', '/game');
      if (!exists('/game/STRONG.SAV'))
        FS.mkdir('/game/STRONG.SAV');         /* where the game keeps its configuration and saves */
    } catch (e) {
      console.error('copying the game files failed', e);
    }
    Module.portSyncDrive();
  };

  /* write the volume back to IndexedDB: one write at a time, and one more after it when the game
     changed files meanwhile; `done` runs once what the game wrote so far is stored */
  var syncing = false, again = false, waiting = [];
  Module.portSyncDrive = function (done) {
    if (done)
      waiting.push(done);
    if (syncing) {
      again = true;
      return;
    }
    syncing = true;
    var run = waiting;
    waiting = [];
    FS.syncfs(false, function (err) {
      if (err)
        console.error('writing the IndexedDB volume failed', err);
      syncing = false;
      run.forEach(function (f) { f(); });
      if (again || waiting.length) {
        again = false;
        Module.portSyncDrive();
      }
    });
  };

  /* the game is over (Quit, ESC at the set-up prompt; port_exit in port_sdl.c): silence it, and
     once the drive is written back, start again */
  Module.portQuit = function () {
    var sdl = Module.SDL3;
    if (sdl && sdl.audioContext)
      sdl.audioContext.suspend();
    Module.portSyncDrive(function () { location.reload(); });
  };

  Module.preRun = Module.preRun || [];
  Module.preRun.push(function () {
    Module.addRunDependency('idbfs');
    FS.mkdir('/game');
    FS.mount(IDBFS, {}, '/game');
    FS.syncfs(true, function (err) {
      if (err)
        console.error('reading the IndexedDB volume failed', err);
      Module.removeRunDependency('idbfs');
    });
  });
})();
