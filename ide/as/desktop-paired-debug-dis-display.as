// Copyright (c) 2026 bhgv
// EN: Present a selected SWF on a plain stage clocked by the active Dis session.
// RU: Показывать выбранный SWF в окне, тактируемом активным сеансом Dis.

desktopDisDisplay = false; // Current screen and its pending SWF read.


// EN: Open the picker for the active Dis session; release the prior screen only for a new selection.
// RU: Открыть выбор файла для сеанса Dis; закрыть старое окно только при выборе нового файла.
chooseDesktopDisDisplay = function() {
    if (desktopDisTasks && desktopDebugTask) {
        var previous = desktopDisDisplay;
        var path = previous.path || "";
        var opened = _root.openDesktopFileDialog("Open SWF display", "Dis", false, path, function(selected) {
            if (selected && desktopDisTasks && desktopDebugTask) {
                var started = _root.openDesktopDisDisplay(selected);
            }
        });
    } else {
        var note = _root.openDesktopFloatingNote(false, "Dis display", "Start or attach a Dis debug session first.",
            Math.max(90, (desktopFrontWidth - 574) / 2), 64, true);
    }
};


// EN: Snapshot path from workspace VFS without polling the player before a Dis run is confirmed.
// RU: Снять копию path из VFS и дождаться подтверждения выполнения Dis перед тактами плеера.
openDesktopDisDisplay = function(path) {
    var old = desktopDisDisplay;
    if (old.movieWindow) {
        var closed = _root.closeDesktopFloatingNote(old.movieWindow);
    }
    var screen = [];
    screen.path = path;
    screen.disDisplay = true;
    screen.movieStandalone = true;
    screen.sceneTesting = true;
    screen.movieOutput = "Reading " + path + "…";
    desktopDisDisplay = screen;
    var opened = _root.openDesktopMovieWindow(screen, screen.movieOutput);
    var task = _root.readDesktopMovieAsset(path, 4259840);
    screen.movieTask = task;
    var waiting = task.onDone(function(reply) {
        if (screen == desktopDisDisplay && screen.sceneTesting) {
            screen.movieTask = false;
            if (!reply.status && reply.value) {
                screen.sceneMovie = hostInput.openMoviePreview(reply.value);
            }
            if (screen.sceneMovie) {
                var followed = _root.followDesktopDisDisplay();
            } else {
                var failed = _root.updateDesktopFloatingNote(screen.movieWindow, "Could not open " + path);
            }
        }
    });
};


// EN: Read copied Dis task states so steps, pending pauses and other stopped residents hold the screen.
// RU: По копиям состояний Dis удерживать экран во время шага, запроса паузы и остановки другой задачи.
desktopDisDisplayRunning = function() {
    var running = false;
    var held = false;
    var rows = desktopDebugTaskRows;
    var at = 0;
    while (!held && at < rows.length) {
        var state = rows[at][1];
        held = state == "p" || state == "s" || state == "t";
        running = running || state == "r";
        at = at + 1;
    }
    return desktopDisTasks && running && !held;
};


// EN: Cancel the only scheduled tick while held; re-arm it after an acknowledged resume.
// RU: Отменить единственный назначенный такт на паузе и вернуть его после подтверждённого продолжения.
followDesktopDisDisplay = function() {
    var screen = desktopDisDisplay;
    if (screen && screen.sceneTesting && screen.sceneMovie) {
        var running = _root.desktopDisDisplayRunning();
        if (running) {
            if (!screen.movieTimer) {
                var step = _root.advanceDesktopDisDisplay(screen);
            }
        } else {
            if (screen.movieTimer) {
                var canceled = clearTimeout(screen.movieTimer);
                screen.movieTimer = false;
            }
            if (!screen.sceneMovie.image) {
                var paused = _root.updateDesktopFloatingNote(screen.movieWindow, "Waiting for Dis to continue");
            }
        }
    }
};


// EN: Draw one ordinary playback tick and arrange the next one at the guest's authored frame rate.
// RU: Показать обычный такт проигрывателя и назначить следующий с авторской частотой кадров.
advanceDesktopDisDisplay = function(screen) {
    if (screen == desktopDisDisplay && screen.sceneTesting && _root.desktopDisDisplayRunning()) {
        var guest = screen.sceneMovie;
        if (guest.tick()) {
            var pane = screen.movieWindow.pane;
            var raster = pane.getInstanceAtDepth(6);
            if (!raster || raster.previewRevision != guest.revision) {
                var painted = _root.paintDesktopMovieWindow(screen.movieWindow);
                var shown = _root.presentDesktopEditor(pane);
            }
            screen.movieTimer = setTimeout(function() {
                screen.movieTimer = false;
                var next = _root.advanceDesktopDisDisplay(screen);
            }, 1000 / (guest.rate || 12));
        } else {
            var stopped = _root.stopDesktopSVGTest(screen, true);
            var failed = _root.updateDesktopFloatingNote(screen.movieWindow, "SWF playback stopped");
        }
    }
};
