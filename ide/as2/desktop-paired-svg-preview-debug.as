// Copyright (c) 2026 bhgv
// EN: Present a stopped local movie and its native controls in the ordinary IDE.
// RU: Показывать остановленный ролик и его команды отладки в обычной IDE.

desktopMovieDebugger = false;  // Selected local movie session / выбранная сессия ролика.


// EN: Use the native stop number seen by the UI. A rejected stale command has no effect.
// RU: Использовать показанный номер остановки. Устаревшая команда ничего не меняет.
controlDesktopMovieDebug = function(editor, command) {
    desktopMovieDebugger = editor;
    desktopDebugMenuAttached = false;
    if (editor.movieDebugDirty && command > 1) {
        var restarted = _root.restartDesktopEditedMovie(editor, command == 2);
    } else {
        if (editor.sceneMovie) {
            var paused = editor.sceneMovie.debugStop;
            if ((paused && command > 1) || (!paused && command == 1)) {
                // EN/RU: Select the source form of Step, Next or Finish when mapped.
                if (editor.sceneMovie.debugLine && command > 2) {
                    command = command + 3;
                }
                if (paused && (editor.moviePointQueue.length || editor.moviePointPending)) {
                    editor.movieResume = [command, paused];
                } else {
                    var accepted = _root.sendDesktopMovieDebug(editor, editor.sceneMovie, command, paused * 1);
                }
            }
        }
    }
};


// EN: Keep polling across an acknowledged resume until the guest leaves that stop.
// RU: Опросить гостя после принятой команды, пока он не покинет эту остановку.
sendDesktopMovieDebug = function(editor, guest, command, stop) {
    if (guest.control(command, stop)) {
        editor.movieLeavingStop = stop;
        var woke = _root.wakeDesktopSVGDebug(editor);
    }
};


// EN: Schedule a mailbox read only while the guest can produce a new result.
// RU: Запланировать чтение очереди, если гость может выдать новый результат.
wakeDesktopSVGDebug = function(editor) {
    if (!editor.movieTimer) {
        var guest = editor.sceneMovie;
        var delay = 1000 / 60;
        if (guest && guest.debugStop && !editor.movieLeavingStop) {
            delay = 50;
        }
        editor.movieTimer = setTimeout(function() {
            editor.movieTimer = false;
            var next = _root.advanceDesktopSVGDebug(editor);
        }, delay);
    }
};


// EN: Present copied stage frames, output and stops without executing the guest on this thread.
// RU: Показывать кадры, вывод и остановки по копиям без исполнения гостя в потоке IDE.
advanceDesktopSVGDebug = function(editor) {
    var guest = editor.sceneMovie;
    if (guest && !editor.closed) {
        var alive = guest.tick();
        if (guest.output) {
            var output = _root.updateDesktopSVGTestOutput(editor, guest.output);
        }
        if (alive) {
            var loading = _root.pumpDesktopMovieAsset(editor, guest);
            var mapped = _root.acceptDesktopMovieAssetSources(editor, guest);
            var edit = desktopDebugCondition;
            if (edit && edit.pending && edit.guest == guest) {
                var accepted = _root.pollDesktopMovieWatchValue(edit);
            }
            if (editor.movieLeavingStop != guest.debugStop) {
                editor.movieLeavingStop = 0;
            }
            var points = _root.pumpDesktopMoviePoints(editor, guest);
            if (editor.movieContinueRebuild && guest.debugStop) {
                editor.movieContinueRebuild = false;
                var continued = _root.controlDesktopMovieDebug(editor, 2);
            }
            var window = editor.movieWindow;
            var film = window.pane.getInstanceAtDepth(6);
            var tasksChanged = editor.movieTasksText != guest.debugTasks;
            var selectionChanged = false;
            if (tasksChanged) {
                var tasks = _root.desktopDebugTaskList(guest.debugTasks);
                selectionChanged = editor.movieTask != tasks[0];
                if (!selectionChanged) {
                    var follow = _root.desktopDebugNewStop(editor.movieTasks, tasks[0], tasks[1]);
                    if (follow) {
                        var selected = guest.selectTask(follow[0] * 1);
                    }
                }
                editor.movieTasksText = guest.debugTasks;
                editor.movieTask = tasks[0];
                editor.movieTasks = tasks[1];
                editor.movieWorkersActive = false;
                var at = 1;
                while (at < editor.movieTasks.length) {
                    var state = editor.movieTasks[at][1];
                    editor.movieWorkersActive = editor.movieWorkersActive || state == "r" || state == "p";
                    at = at + 1;
                }
            }
            var treeChanged = _root.syncDesktopMovieClipTree(editor);
            var snapshot = guest.debugText;
            var old = editor.movieDebugText;
            var changed = selectionChanged || snapshot != old || editor.movieLastStop != guest.debugStop;
            if (changed) {
                editor.movieDebugText = snapshot;
                editor.movieLastStop = guest.debugStop;
                if (guest.debugStop && !editor.movieWatch) {
                    var opened = _root.openDesktopMovieWatch(editor);
                }
                if (editor.movieWatch) {
                    var watch = _root.updateDesktopMovieWatch(editor, snapshot);
                }
                var source = _root.openDesktopMovieSource(editor, true);
            } else {
                if (tasksChanged && editor.movieWatch) {
                    var watch = editor.movieWatch;
                    watch.tasks = editor.movieTasks;
                    if (watch.window && !watch.window.closed) {
                        var drawn = _root.paintDesktopWatchPane(watch, watch.window.pane, watch.window.pane.details, watch.tasks);
                        var shown = _root.presentDesktopEditor(watch.window.pane);
                    }
                }
            }
            if (editor.movieWatch && editor.movieWatch.pagePending) {
                var page = _root.pollDesktopMovieWatchPage(editor.movieWatch);
            }
            var tree = editor.movieClipTree;
            if (tree.openScript) {
                tree.openScript = false;
                var opened = _root.openDesktopMovieClipScript(editor, tree.byId["clip:" + tree.focus]);
            }
            if (changed || treeChanged || film.previewRevision != guest.revision) {
                editor.movieFrame = guest.frame;
                var painted = _root.paintDesktopMovieWindow(window);
                var shown = _root.presentDesktopEditor(window.pane);
            }
            var pending = editor.movieLeavingStop || editor.moviePointPending ||
                editor.moviePointQueue.length || editor.movieResume || tree.pending;
            var runningTimeline = editor.movieTasks[0][1] != "s";
            if (selected || pending || runningTimeline || editor.movieWorkersActive) {
                var awake = _root.wakeDesktopSVGDebug(editor);
            }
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
    if (desktopMovieDebugger && desktopMovieDebugger.movieWindow.id == editor.movieWindow.id) {
        desktopMovieDebugger = false;
    }
    var watch = editor.movieWatch;
    editor.movieWatch = false;
    var retired = _root.hideDesktopDebugTabs(editor.movieSourceGroup, false);
    editor.movieSourceGroup = false;
    if (watch.window && !watch.window.closed) {
        var closed = _root.closeDesktopFloatingNote(watch.window);
    }
};


// EN: Paint the commands available to this movie's debugger below its draggable header.
// RU: Нарисовать доступные команды отладки ролика под перемещаемым заголовком.
paintDesktopSVGDebugButtons = function(pane, width, remote) {
    var labels = ["Pause", "Continue", "Step in", "Step over", "Step out", "Watch", "Output"];
    var ids = [10, 11, 12, 13, 14, 15, 7];
    if (remote) {
        labels = ["Pause", "Continue", "Step in", "Step over", "Step out", "Watch"];
        ids = [10, 11, 12, 13, 14, 15];
    }
    var cell = (width - 12) / labels.length;
    var at = 0;
    while (at < labels.length) {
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
    if (snapshot.indexOf("debug.state=stopped") == 0) {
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
