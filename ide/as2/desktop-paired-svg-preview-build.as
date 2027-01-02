// Copyright (c) 2026 bhgv
// EN: Reuse an exact compiled snapshot and launch Test or Debug for that revision.
// RU: Переиспользовать собранный снимок и запускать Test или Debug данной ревизии.


// EN: Open the matching native guest with the accepted bytes and frame rate.
// RU: Открыть подходящего гостя с принятыми байтами и частотой кадров.
launchDesktopSVGGuest = function(editor, data, drafts) {
    var old = editor.sceneMovie;
    var restart = editor.movieRestart;
    var guest = false;
    if (editor.sceneDebug) {
        var split = data.indexOf("\n");
        var manifest = data.indexOf("\n", split + 1);
        var startAtSource = manifest > split + 1;
        if (editor.movieStandalone && editor.movieLanguage == "as3") {
            startAtSource = true;
        }
        guest = hostInput.openMovieDebug(data.substring(0, split), editor.sceneMovieRate,
            data.substring(split + 1, manifest), startAtSource);
    } else {
        guest = hostInput.openMoviePreview(data);
    }
    if (guest) {
        editor.sceneMovie = guest;
        editor.movieClipTree = false;
        if (editor.sceneDebug) {
            editor.movieDebugDrafts = drafts || [];
            var clipsEnd = data.indexOf("\n", manifest + 1);
            editor.movieDebugManifest = data.substr(clipsEnd + 1);
            var clips = data.substring(manifest + 1, clipsEnd).split("\t");
            editor.movieClipDictionary = [];
            var at = 0;
            while (at + 2 < clips.length) {
                editor.movieClipDictionary["symbol:" + clips[at]] = [clips[at + 1], clips[at + 2]];
                at = at + 3;
            }
        }
        if (restart) {
            var cancelled = clearTimeout(editor.movieTimer);
            editor.movieTimer = false;
            var asset = _root.cancelDesktopMovieAsset(old);
            var closed = old.close();
            var synced = _root.syncDesktopDebugEdits(editor);
            if (editor.moviePendingPaths) {
                var remapped = _root.remapDesktopAS3Units(editor);
            }
            editor.movieRestart = false;
            editor.movieDebugText = "";
        }
        editor.sceneNotice = "";
        if (editor.sceneDebug) {
            desktopMovieDebugger = editor;
            desktopDebugMenuAttached = false;
            if (editor.movieStandalone && !restart) {
                var tools = _root.showDesktopDebugRemote();
            }
            if (!editor.movieStandalone && !restart) {
                editor.movieOutput = "Waiting for trace()…";
                if (!startAtSource) {
                    editor.movieOutput = "This movie has no compiled AS2 source. trace() output appears here.";
                }
                var watch = _root.openDesktopMovieWatch(editor);
                var output = _root.showDesktopSVGTestOutput(editor);
            }
            var catalog = _root.registerDesktopMovieSources(editor);
            var points = _root.startDesktopMoviePoints(editor);
            var subscribed = _root.wakeDesktopSVGDebug(editor);
            var ready = _root.advanceDesktopSVGDebug(editor);
        } else {
            var waiting = _root.updateDesktopSVGTestOutput(editor, "Running. Waiting for trace()…");
            var played = _root.advanceDesktopSVGTest(editor);
        }
    } else {
        var failed = _root.failDesktopMovieBuild(editor, "Could not open the movie");
    }
};


// EN: Launch one frozen build. Only an accepted scene snapshot can use its revision cache.
// RU: Запустить одну сборку снимка. Кеш ревизии доступен для принятого снимка сцены.
prepareDesktopSVGGuest = function(editor, focus, reply, drafts) {
    editor.sceneMovieRate = reply[3];
    var key = reply[5] + "|" + focus + "|" + reply[4] + "|" + !!editor.sceneDebug;
    var cacheable = !drafts || !drafts.length;
    var cached = editor.movieCache;
    if (cacheable && cached && cached[0] == key) {
        var replay = _root.launchDesktopSVGGuest(editor, cached[1]);
    } else {
        var ticket = editor.movieTicket;
        var task = _root.buildDesktopSVGTest(reply[2], _root.buildDesktopSVGMovie,
            _root.desktopSVGMovieTools(editor.frameActions), [focus, reply[4]], !!editor.sceneDebug, drafts);
        editor.movieTask = task;
        var watched = task.onDone(function(result) {
            if (!editor.closed && editor.sceneTesting && ticket == editor.movieTicket) {
                editor.movieTask = false;
                var data = result.value;
                if (editor.movieRestart && editor.movieRestart[0] != editor.movieDebugEditEpoch) {
                    var changed = _root.failDesktopMovieBuild(editor, "Source changed again. Continue to rebuild.");
                } else {
                    if (result.status || !data) {
                        var message = "Could not build the movie";
                        if (result.status) {
                            message = message + " (worker status " + result.status + ")";
                        }
                        var failed = _root.failDesktopMovieBuild(editor, message);
                    } else {
                        if (!data.indexOf("!")) {
                            var failed = _root.failDesktopMovieBuild(editor, data.substr(1));
                        } else {
                            if (cacheable) {
                                editor.movieCache = [key, data];
                            }
                            var ready = _root.launchDesktopSVGGuest(editor, data, drafts);
                        }
                    }
                }
            }
        });
    }
};
