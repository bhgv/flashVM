// Copyright (c) 2026 bhgv
// EN: Reuse an exact compiled snapshot and launch Test or Debug for that revision.
// RU: Переиспользовать собранный снимок и запускать Test или Debug данной ревизии.


// EN: Open the matching native guest with the accepted bytes and frame rate.
// RU: Открыть подходящего гостя с принятыми байтами и частотой кадров.
launchDesktopSVGGuest = function(editor, data) {
    if (editor.sceneDebug) {
        var split = data.indexOf("\n");
        var manifest = data.indexOf("\n", split + 1);
        editor.movieDebugManifest = data.substr(manifest + 1);
        editor.sceneMovie = hostInput.openMovieDebug(data.substring(0, split), editor.sceneMovieRate,
            data.substring(split + 1, manifest), !!(manifest - split - 1));
    } else {
        editor.sceneMovie = hostInput.openMoviePreview(data);
    }
    if (editor.sceneMovie) {
        editor.sceneNotice = "";
        if (editor.sceneDebug) {
            var points = _root.startDesktopMoviePoints(editor);
            var ready = _root.advanceDesktopSVGDebug(editor);
        } else {
            var waiting = _root.updateDesktopSVGTestOutput(editor, "Running. Waiting for trace()…");
            var played = _root.advanceDesktopSVGTest(editor);
        }
    } else {
        var failed = _root.failDesktopSVGTest(editor, "Could not open the movie");
    }
};


// EN: Cache only successful data for the exact revision, focus slot and registration.
// RU: Запомнить пригодные данные лишь для точной ревизии, символа и точки регистрации.
prepareDesktopSVGGuest = function(editor, focus, reply) {
    editor.sceneMovieRate = reply[3];
    var key = reply[5] + "|" + focus + "|" + reply[4] + "|" + !!editor.sceneDebug;
    var cached = editor.movieCache;
    if (!!cached * !(cached[0].length - key.length) * !key.indexOf(cached[0])) {
        var replay = _root.launchDesktopSVGGuest(editor, cached[1]);
    } else {
        var ticket = editor.movieTicket;
        var task = _root.buildDesktopSVGTest(reply[2], _root.buildDesktopSVGMovie,
            _root.desktopSVGMovieTools(editor.frameActions), [focus, reply[4]], !!editor.sceneDebug);
        editor.movieTask = task;
        var watched = task.onDone(function(result) {
            if (!editor.closed * editor.sceneTesting * !(ticket - editor.movieTicket)) {
                editor.movieTask = false;
                var data = result.value;
                if (!!result.status + !data) {
                    var failed = _root.failDesktopSVGTest(editor, "Could not build the movie");
                } else {
                    if (!data.indexOf("!")) {
                        var failed = _root.failDesktopSVGTest(editor, data.substr(1));
                    } else {
                        editor.movieCache = [key, data];
                        var ready = _root.launchDesktopSVGGuest(editor, data);
                    }
                }
            }
        });
    }
};
