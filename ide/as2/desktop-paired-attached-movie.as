// Copyright (c) 2026 bhgv
// EN: Display the external player's frozen scene with the same tree and history as Debug Movie.
// RU: Показывать снимок подключённого плеера с тем же деревом и историей Debug Movie.

desktopAttachedMovie = false; // Single active attached Flash playback view.

desktopAttachedFlash = false; // Flash selected by the normal debug palette.


// EN: Remember the selected target kind even without source symbols and retire views on detach.
// RU: Запомнить вид цели без символов и закрыть старый просмотр при отключении.
trackDesktopAttachedMovie = function(action) {
    if (action == 37 || action == 38 || action == 45) {
        desktopDisDraft = false;
        desktopDisIncludes = [];
        if (desktopDisDisplay.movieWindow && !desktopDisDisplay.movieWindow.closed) {
            var hidden = _root.closeDesktopFloatingNote(desktopDisDisplay.movieWindow);
        }
        desktopAttachedFlash = action == 37;
        desktopDebugMenuAttached = action == 37 || action == 38;
        if (desktopAttachedMovie && desktopAttachedMovie.movieWindow) {
            var closed = _root.closeDesktopFloatingNote(desktopAttachedMovie.movieWindow);
        }
    }
};


// EN: Own one cancellable subscription per preview. A native event byte advances
// the shared sequence, which wakes the desktop without a timer or repeated open.
// RU: Владеть одной отменяемой подпиской на просмотр. Байт события продвигает
// общую последовательность, будит рабочий стол без таймера и повторных open.
watchDesktopAttachedMovie = function(editor) {
    var sequence = 0;
    var work = asinc function() {
        var events = vfs.open("/debug-target/.debug-movie-events");
        while (events.readEvent() == 1) {
            sequence = sequence + 1;
        }
        var closed = events.close();
    };
    var observed = sequence.onChangeVarAsinc(function(previous, current) {
        if (!editor.closed && current != previous) {
            var refreshed = _root.refreshDesktopAttachedMovie(editor);
        }
    });
    editor.eventTask = work();
    var finished = editor.eventTask.onDone(function(reply) {
        var detached = sequence.onChangeVarAsinc(null);
        editor.eventTask = false;
        if (!editor.closed) {
            editor.movieDebugText = "Attached movie event stream unavailable";
            var drawn = _root.paintDesktopMovieWindow(editor.movieWindow);
            var shown = _root.presentDesktopEditor(editor.movieWindow.pane);
        }
    });
};


// EN: Decode a remote snapshot and let the shared tree manage selection history.
// RU: Декодировать удалённый снимок и передать историю общему дереву.
acceptDesktopAttachedMovie = function(editor, text) {
    var guest = editor.sceneMovie;
    var split = text.indexOf("\n");
    var end = text.indexOf("\n\n", split + 1);
    var meta = text.substring(0, split).split(" ");
    var epoch = meta[0] * 1;
    if (epoch != editor.remoteMeta[0]) {
        editor.movieClipTree = false;
        guest.image = false;
        var old = editor.movieWindow.pane.getInstanceAtDepth(6);
        if (old) {
            var removed = old.removeMovieClip();
        }
    }
    var bits = text.substr(end + 2);
    if (bits) {
        var bitmap = hostInput.setMovieSceneImage(guest, meta[4] * 1, meta[5] * 1, bits);
    }
    editor.remoteMeta = meta;
    guest.debugStop = meta[1] * 1;
    guest.debugSceneAck = meta[2] * 1;
    guest.debugSceneRevision = (guest.debugSceneRevision | 0) + 1;
    guest.debugScene = text.substring(split + 1, end);
    editor.movieDebugText = "Running";
    if (guest.debugStop) {
        editor.movieDebugText = "Paused";
    }
    var changed = _root.syncDesktopMovieClipTree(editor);
    var tree = editor.movieClipTree;
    if (tree.openScript) {
        tree.openScript = false;
        var row = tree.byId["clip:" + tree.focus];
        var source = _root.openDesktopMovieClipScript(editor, row);
    }
    var drawn = _root.paintDesktopMovieWindow(editor.movieWindow);
    var shown = _root.presentDesktopEditor(editor.movieWindow.pane);
};


// EN: Read once after publication; coalesce events arriving during the read.
// RU: Читать один раз после публикации, объединяя события во время чтения.
tickDesktopAttachedMovie = function(editor) {
    var task = _root.readDesktopAttachedMovie(editor.remoteMeta, _root.desktopFrameUTF8Text);
    editor.reading = task;
    var subscribed = task.onDone(function(reply) {
        if (!editor.closed) {
            editor.reading = false;
            if (!reply.status && reply.value) {
                if (reply.value != "=") {
                    var accepted = _root.acceptDesktopAttachedMovie(editor, reply.value);
                }
            } else {
                editor.movieDebugText = "Attached movie unavailable";
                var drawn = _root.paintDesktopMovieWindow(editor.movieWindow);
                var shown = _root.presentDesktopEditor(editor.movieWindow.pane);
            }
            if (editor.sceneRefresh) {
                editor.sceneRefresh = false;
                var queued = _root.refreshDesktopAttachedMovie(editor);
            }
        }
    });
};


// EN: Send one view command with the current exact image generation.
// RU: Передать команду просмотра с текущим точным поколением образа.
requestDesktopAttachedClip = function(editor, kind, value, y) {
    var command = "scene " + editor.remoteMeta[0] + " " + editor.sceneMovie.debugStop + " " + kind + " " + Math.floor(value);
    if (kind == 2) {
        command = command + " " + Math.floor(y);
    }
    var bytes = [];
    var at = 0;
    while (at < command.length) {
        bytes[at] = command.charCodeAt(at);
        at = at + 1;
    }
    var task = _root.sendDesktopAttachedMovie(bytes);
    var subscribed = task.onDone(function(reply) {
        if (!editor.closed) {
            if (reply.status || !reply.value) {
                editor.movieClipTree.pending = false;
                editor.movieClipTree.next = false;
                var refreshed = _root.refreshDesktopAttachedMovie(editor);
            }
        }
    });
    return true;
};


// EN: Use the attached catalog and ordinary source tabs to reveal a selected frame.
// RU: Открыть кадр по подключённому каталогу в обычных вкладках исходников.
openDesktopAttachedClipSource = function(path, line) {
    var watch = desktopWatch;
    if (watch) {
        var group = watch.sourceGroup;
        if (!group) {
            group = _root.makeDesktopDebugTabs(watch, true);
            watch.sourceGroup = group;
        }
        if (path.indexOf("/") != 0) {
            path = "/" + path;
        }
        var tab = _root.desktopDebugTab(group, 0, path, "as2");
        var opened = _root.visitDesktopDebugTab(group, tab, line * 1, 0, true);
    }
};


// EN: Open the independent attached preview from the debugger's Watch shell.
// RU: Открыть независимый предпросмотр из панели Watch подключённого отладчика.
openDesktopAttachedMovie = function() {
    var editor = desktopAttachedMovie;
    if (!editor || editor.closed) {
        editor = [];
        desktopAttachedMovie = editor;
        editor.sceneDebug = true;
        editor.remoteMovie = true;
        editor.sceneMovie = [];
        editor.remoteMeta = [0, 0, 0, 0];
        editor.movieDebugText = "Reading attached movie";
    }
    editor.movieWindow = _root.openDesktopFloatingNote(editor.movieWindow, "Attached Movie", "",
        150, 70, false, editor);
    var focused = _root.focusDesktopAttachedMovieKeys(editor.movieWindow);
    if (!editor.eventTask) {
        var watching = _root.watchDesktopAttachedMovie(editor);
    }
};


// EN: Retire async work when the floating window closes.
// RU: Прекратить фоновые запросы при закрытии плавающего окна.
closeDesktopAttachedMovie = function(editor) {
    editor.closed = true;
    if (editor.reading) {
        var cancelled = editor.reading.cancel();
    }
    if (editor.eventTask) {
        var retired = editor.eventTask.cancel();
    }
    desktopAttachedMovie = false;
};
