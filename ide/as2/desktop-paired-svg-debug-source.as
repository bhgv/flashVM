// Copyright (c) 2026 bhgv
// EN: View the exact compiled source in the normal editor with read-only debug navigation.
// RU: Показывать точный собранный исходник штатным редактором в режиме чтения.


// EN: Find a frozen source unit on a worker and decode it using the editor's UTF-8 rules.
// RU: Найти исходник снимка в рабочем потоке и декодировать по правилам UTF-8 редактора.
asinc function readDesktopMovieDebugSource(manifest, unit, bytes, decode) {
    var key = unit + " ";
    var rows = manifest.split("\n");
    var text = "";
    var at = 0;
    while (!text && at < rows.length) {
        var row = rows[at];
        if (row.indexOf(key) == 0) {
            text = decode(bytes(row.substr(key.length)), String);
        }
        at = at + 1;
    }
    return text;
}


// EN: Reveal a source coordinate without changing the execution marker.
// RU: Показать координату, сохраняя отдельную метку исполнения.
revealDesktopMovieLine = function(draft, line, column) {
    draft.requestedLine = line;
    draft.requestedColumn = column | 0;
    if (draft.task && line) {
        var queued = _root.queueDesktopEditorJob(draft, ["debugLine", 0, line, draft.requestedColumn], false);
    }
};


// EN: Automatically follow a mapped movie stop, retaining files in its tab stack.
// RU: Автоматически открыть исходник остановки ролика и сохранить остальные вкладки.
openDesktopMovieSource = function(editor, follow, preserve) {
    var guest = editor.sceneMovie;
    var watch = editor.movieWatch;
    var group = editor.movieSourceGroup;
    var draft = false;
    if (guest.debugUnit && guest.debugLine && watch.path) {
        if (!group) {
            group = _root.makeDesktopDebugTabs(editor, false);
            editor.movieSourceGroup = group;
        }
        var path = watch.path;
        var language = "as2";
        if (editor.movieStandalone) {
            path = editor.movieSourceLabel;
            if (editor.movieSourcePaths) {
                path = editor.movieSourcePaths[guest.debugUnit] || path;
            }
            language = editor.movieLanguage;
        }
        var tab = _root.desktopDebugTab(group, guest.debugUnit, path, language);
        group.stopped = tab;
        group.line = guest.debugLine;
        var reveal = guest.debugLine;
        if (preserve && group.active && group.active.tab[0] == tab[0]) {
            reveal = 0;
        }
        draft = _root.visitDesktopDebugTab(group, tab, reveal, 0, !follow);
    } else {
        if (group && follow) {
            var cleared = _root.desktopDebugStopTab(group, false, 0);
        }
    }
    return draft;
};


// EN: Run lexical navigation for the exact copied stop, even if its file needed loading.
// RU: Выполнить переход для конкретной остановки, даже если исходник ещё загружается.
navigateDesktopDebugBinding = function(draft, watch, action) {
    if (draft && action > 1 && watch.symbol) {
        draft.navigationSerial = (draft.navigationSerial | 0) + 1;
        var owner = watch.functionName;
        var line = watch.line;
        if (watch.sceneSymbol) {
            owner = "";
            line = 0;
        }
        draft.navigation = [action, watch.symbol, owner, watch.serial, draft.navigationSerial, line];
        var started = _root.runDesktopMovieNavigation(draft);
    }
};


// EN: Accept callbacks only while the same reader and stop still own the request.
// RU: Принимать ответы, пока запрос принадлежит тому же исходнику и остановке.
desktopDebugNavigationCurrent = function(draft, request) {
    var watch = _root.desktopDebugSourceWatch(draft);
    return !draft.closed && !!watch.ready && watch.serial == request[3] &&
        draft.navigationSerial == request[4];
};


// EN: Search using the existing lexical index and the exact immutable editor revision.
// RU: Искать штатным лексическим индексом в точной неизменяемой ревизии редактора.
runDesktopMovieNavigation = function(draft) {
    var request = draft.navigation;
    if (request && draft.task && _root.desktopDebugNavigationCurrent(draft, request)) {
        if (draft.navigationTask) {
            var cancelled = draft.navigationTask.cancel();
        }
        var snapshot = _root.queueDesktopEditorJob(draft, ["view"], function(frame) {
            if (_root.desktopDebugNavigationCurrent(draft, request)) {
                var task = _root.findDesktopWatchUse(draft.debugText, draft.language,
                    _root.desktopCodeFrontend(), request[1], request[2], request[0], frame[5][4], request[5]);
                draft.navigationTask = task;
                var watched = task.onDone(function(reply) {
                    if (_root.desktopDebugNavigationCurrent(draft, request)) {
                        draft.navigationTask = false;
                        draft.navigation = false;
                        if (!reply.status && reply.value > 0) {
                            var jumped = _root.queueDesktopEditorJob(draft, ["tagJump", frame[6], reply.value - 1], false);
                        } else {
                            draft.message = "No unambiguous source position for " + request[1];
                            var shown = _root.showDesktopClipSource(draft);
                        }
                    }
                });
            }
        }, false);
    }
};


// EN: Switch source tabs in file order or drive the session that owns this reader.
// RU: Переключить вкладки по порядку либо управлять сессией открытого исходника.
handleDesktopDebugSourceShortcut = function(draft, code, control) {
    var group = draft.debugGroup;
    var handled = false;
    if (control && !desktopEditorShift && (code == 33 || code == 34)) {
        var index = draft.tab[0] + 1;
        if (code == 33) {
            index = draft.tab[0] - 1;
        }
        if (index >= 0 && index < group.tabs.length) {
            var shown = _root.visitDesktopDebugTab(group, group.tabs[index], 0, 0, true);
        }
        handled = true;
    }
    if (!control && !desktopDebugSourceMenu) {
        var breakpoints = _root.desktopDebugSourceCanBreak(draft);
        if (code == 120 && !desktopEditorShift && breakpoints && draft.task) {
            var toggled = _root.requestDesktopDebugCaretPoint(draft, 43, true);
            handled = true;
        }
        if (!group.remote && code == 116 && desktopEditorShift) {
            var stopped = _root.stopDesktopSVGTest(group.owner);
            handled = true;
        }
        var hit = _root.desktopDebugPlaybackKey(code, breakpoints);
        if (!handled && hit && group.active == draft && (!group.remote || group.owner == desktopWatch)) {
            if (group.remote) {
                var sent = _root.controlDesktopAttachedMovie(hit);
            } else {
                var sent = _root.controlDesktopMovieDebug(group.owner, hit - 9);
            }
            handled = true;
        }
    }
    return handled;
};


// EN: Loosen navigation and selection only; a paused snapshot can never be edited.
// RU: Разрешить навигацию и выделение. Изменять снимок остановки нельзя.
handleDesktopMovieSourceKey = function(draft, kind, code, phase, text, control) {
    if (kind == 1 && phase) {
        var shortcut = _root.handleDesktopDebugSourceShortcut(draft, code, control);
        if (!shortcut && (code == 27 || (control && code == 87))) {
            var closed = _root.hideDesktopDebugTabs(draft.debugGroup, true);
            var shown = _root.presentDesktopEditor(false, true);
        } else {
            var direction = code > 32 && code <= 40;
            if (!shortcut && (direction || (control && (code == 65 || code == 67)))) {
                var moved = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return true;
};
