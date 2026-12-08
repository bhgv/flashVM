// Copyright (c) 2026 bhgv
// EN: Present a stopped local movie and its native controls in the ordinary IDE.
// RU: Показывать остановленный ролик и его команды отладки в обычной IDE.

desktopMovieDebugger = false;  // Selected local movie session / выбранная сессия ролика.


// EN: Open the Watch belonging to this movie, without taking over an external target.
// RU: Открыть Watch данного ролика, не перехватывая внешнюю сессию.
openDesktopMovieWatch = function(editor) {
    var watch = editor.movieWatch;
    if (!watch) {
        watch = [];
        watch.localEditor = editor;
        watch.open = [];
        watch.pins = [];
        watch.mode = 0;
        watch.top = 0;
        editor.movieWatch = watch;
    }
    var text = "Pause the movie to inspect its variables.";
    watch.window = _root.openDesktopFloatingNote(watch.window, "Movie Watch", text,
        Math.max(90, desktopFrontWidth - 465), 152, false);
    if (!watch.window.debugWatch) {
        watch.window.debugWatch = watch;
        watch.window.width = 404;
        watch.window.height = 305;
        var bound = _root.bindDesktopFloatingNote(watch.window, desktopFrontWidth, desktopFrontHeight);
    }
    var shown = _root.presentDesktopEditor(watch.window.pane, true);
};


// EN: Decode the common copied stop rows into the local Watch tree and stack.
// RU: Разобрать общие строки остановки для локального дерева Watch и стека.
updateDesktopMovieWatch = function(editor, snapshot) {
    var watch = editor.movieWatch;
    watch.ready = !snapshot.indexOf("debug.state=stopped");
    watch.partial = !!(snapshot.indexOf("debug.watch.partial=1") + 1);
    watch.avm1 = true;
    watch.focus = "";
    watch.selected = "";
    watch.symbol = "";
    watch.sceneSymbol = false;
    watch.sourceNote = "";
    watch.path = "";
    watch.line = editor.sceneMovie.debugLine;
    watch.functionName = "";
    watch.stack = [];
    var values = [];
    var lines = snapshot.split("\n");
    var at = 0;
    while (watch.ready * Math.max(0, lines.length - at)) {
        var row = lines[at];
        if (!row.indexOf("debug.watch=")) {
            var added = values.push(row.substr(12));
        }
        if (!row.indexOf("debug.frame.")) {
            var frame = row.substr(row.indexOf("=") + 1).split(" ");
            var engine = ["interpreter", "JIT", "native"][frame[1]];
            var caption = frame.slice(2).join(" ");
            var added = watch.stack.push([[false, "-", engine, caption, "action " + frame[0]], "", 0]);
        }
        if (!row.indexOf("debug.source.hex=")) {
            watch.path = _root.desktopWatchText(row.substr(17), 512);
        }
        if (!row.indexOf("debug.function.hex=")) {
            watch.functionName = _root.desktopWatchText(row.substr(19), 256);
        }
        at = at + 1;
    }
    var indexed = _root.desktopWatchIndex(watch, values.join(";"));
    var window = watch.window;
    if (!!window * !window.closed) {
        var drawn = _root.paintDesktopWatchPane(watch, window.pane, window.pane.details, []);
        var shown = _root.presentDesktopEditor(window.pane, true);
    }
};


// EN: Use the native stop number seen by the UI. A rejected stale command has no effect.
// RU: Использовать показанный номер остановки. Устаревшая команда ничего не меняет.
controlDesktopMovieDebug = function(editor, command) {
    desktopMovieDebugger = editor;
    if (editor.sceneMovie) {
        var paused = editor.sceneMovie.debugStop;
        if ((paused * Math.max(0, command - 1)) + (!paused * !(command - 1))) {
            // EN/RU: Select the source form of Step, Next or Finish when mapped.
            if (editor.sceneMovie.debugLine * Math.max(0, command - 2)) {
                command = command + 3;
            }
            if (paused * (editor.moviePointQueue.length + !!editor.moviePointPending)) {
                editor.movieResume = [command, paused];
            } else {
                var accepted = editor.sceneMovie.control(command, paused * 1);
            }
        }
    }
};


// EN: Present copied stage frames, output and stops without executing the guest on this thread.
// RU: Показывать кадры, вывод и остановки по копиям без исполнения гостя в потоке IDE.
advanceDesktopSVGDebug = function(editor) {
    var guest = editor.sceneMovie;
    if (!!guest * !editor.closed) {
        var alive = guest.tick();
        if (guest.output) {
            var output = _root.updateDesktopSVGTestOutput(editor, guest.output);
        }
        if (alive) {
            var points = _root.pumpDesktopMoviePoints(editor, guest);
            var window = editor.movieWindow;
            var film = window.pane.getInstanceAtDepth(6);
            var snapshot = guest.debugText;
            var old = editor.movieDebugText;
            var changed = !!snapshot.indexOf(old) + Math.abs(old.length - snapshot.length);
            if (changed) {
                editor.movieDebugText = snapshot;
                if (!!guest.debugStop * !editor.movieWatch) {
                    var opened = _root.openDesktopMovieWatch(editor);
                }
                if (editor.movieWatch) {
                    var watch = _root.updateDesktopMovieWatch(editor, snapshot);
                }
                if (editor.movieSource) {
                    if (guest.debugLine) {
                        var followed = _root.openDesktopMovieSource(editor, true);
                    } else {
                        editor.movieSource.executionLine = 0;
                        var drawn = _root.paintDesktopBreakpoints(editor.movieSource);
                        if (drawn) {
                            var shown = _root.presentDesktopEditor(editor.movieSource.pane);
                        }
                    }
                }
            }
            if (changed + !!(film.previewRevision - guest.revision)) {
                editor.movieFrame = guest.frame;
                var painted = _root.paintDesktopMovieWindow(window);
                var shown = _root.presentDesktopEditor(window.pane);
            }
            editor.movieTimer = setTimeout(function() {
                editor.movieTimer = false;
                var next = _root.advanceDesktopSVGDebug(editor);
            }, 50);
        } else {
            var message = guest.debugText;
            if (!message) {
                message = "Movie execution ended. Open Output for its last trace.";
            }
            var failed = _root.failDesktopSVGTest(editor, message);
        }
    }
};


// EN: Close this movie's Watch and drop its selected-session identity.
// RU: Закрыть Watch данного ролика и снять выбор его сессии.
retireDesktopMovieWatch = function(editor) {
    if (!!desktopMovieDebugger * !(desktopMovieDebugger.movieWindow.id - editor.movieWindow.id)) {
        desktopMovieDebugger = false;
    }
    var watch = editor.movieWatch;
    editor.movieWatch = false;
    var retired = _root.closeDesktopClipWindow(editor.movieSource);
    if (!!watch.window * !watch.window.closed) {
        var closed = _root.closeDesktopFloatingNote(watch.window);
    }
};


// EN: Paint controls on a second row so small window headers remain draggable.
// RU: Нарисовать команды второй строкой, оставив доступным заголовок.
paintDesktopSVGDebugButtons = function(pane, width) {
    var labels = ["Pause", "Continue", "Step in", "Step over", "Step out", "Watch", "Output"];
    var ids = [10, 11, 12, 13, 14, 15, 7];
    var cell = (width - 12) / labels.length;
    var at = 0;
    while (Math.max(0, labels.length - at)) {
        var shown = _root.paintDesktopSVGSceneButton(pane, ids[at], labels[at],
            [6 + at * cell, 25, cell - 1, 21], false);
        at = at + 1;
    }
    var status = _root.desktopCodeText(pane, "debugStatus", 16, 8, pane._hitHeight - 22,
        width - 16, 20, 2107702);
    status.text = "Preparing movie";
};


// EN: Put a short state and bytecode location beside the live movie image.
// RU: Показать состояние и позицию байткода рядом с изображением ролика.
paintDesktopMovieDebugStatus = function(editor, pane) {
    var snapshot = editor.movieDebugText;
    var status = snapshot;
    if (!snapshot) {
        status = "Preparing movie";
    }
    if (!snapshot.indexOf("debug.state=stopped")) {
        if (editor.movieWatch.line) {
            status = "Paused · " + editor.movieWatch.path + ":" + editor.movieWatch.line;
        } else {
            var start = snapshot.indexOf("debug.offset=") + 13;
            status = "Paused at AVM1 action " + snapshot.substring(start, snapshot.indexOf("\n", start));
        }
    }
    if (pane.debugStatus) {
        pane.debugStatus.text = status;
    }
};
