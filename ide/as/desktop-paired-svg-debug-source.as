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
    while (!text * Math.max(0, rows.length - at)) {
        var row = rows[at];
        if (!row.indexOf(key)) {
            text = decode(bytes(row.substr(key.length)), String);
        }
        at = at + 1;
    }
    return text;
}


// EN: Set the execution arrow and reveal the stopped line without editing the buffer.
// RU: Поставить стрелку выполнения и показать строку остановки без правки буфера.
revealDesktopMovieLine = function(draft, line) {
    draft.executionLine = line;
    if (draft.task) {
        var queued = _root.queueDesktopEditorJob(draft, ["view"], function(frame) {
            if (!draft.closed * !!draft.executionLine) {
                var jumped = _root.queueDesktopEditorJob(draft,
                    ["debugLine", frame[6], draft.executionLine, 1], false);
            }
        }, false);
    }
};


// EN: Open the compiled script for this stop. Retire a superseded decoding task.
// RU: Открыть собранный скрипт данной остановки. Отменить устаревшее чтение.
openDesktopMovieSource = function(editor, follow) {
    var guest = editor.sceneMovie;
    var unit = guest.debugUnit;
    var draft = editor.movieSource;
    if (!!unit * !!guest.debugLine) {
        if (!!draft * !!(draft.debugUnit - unit)) {
            var retired = _root.closeDesktopClipWindow(draft);
            draft = false;
        }
        if (!draft) {
            draft = [];
            desktopClipWindowSerial = desktopClipWindowSerial + 1;
            draft.windowId = desktopClipWindowSerial;
            draft.editor = editor;
            draft.slot = 63;
            draft.number = unit;
            draft.debugSource = true;
            draft.debugUnit = unit;
            draft.language = "as2";
            draft.queue = [];
            draft.title = editor.movieWatch.path;
            draft.x = 94;
            draft.y = 56;
            draft.message = "Reading compiled source";
            editor.movieSource = draft;
            var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
            var task = _root.readDesktopMovieDebugSource(editor.movieDebugManifest, unit,
                _root.desktopFrameBytes, _root.desktopFrameUTF8Text);
            draft.check = task;
            var watched = task.onDone(function(reply) {
                if (!draft.closed * !!editor.sceneDebug) {
                    draft.check = false;
                    var text = reply.value;
                    draft.message = "Source unavailable";
                    if (!reply.status * !!text * !text.indexOf("k")) {
                        draft.message = "";
                        draft.debugText = text.substr(1);
                        var started = _root.startDesktopEditorWorker(draft, draft.debugText, 0, 0);
                        var resized = _root.resizeDesktopEditor(draft);
                        var line = _root.revealDesktopMovieLine(draft, draft.executionLine);
                        var navigation = _root.runDesktopMovieNavigation(draft);
                    }
                    var shown = _root.showDesktopClipSource(draft);
                }
            });
        }
        if (follow + !draft.executionLine) {
            var revealed = _root.revealDesktopMovieLine(draft, guest.debugLine);
        }
        if (!follow) {
            var raised = _root.focusDesktopClipWindow(draft, true);
        }
    }
    return draft;
};


// EN: Follow a source request from Watch using the ordinary lexical index and the exact stop.
// RU: Выполнить переход из Watch штатным индексом для точной остановки.
navigateDesktopMovieSource = function(watch, action) {
    var editor = watch.localEditor;
    var draft = _root.openDesktopMovieSource(editor, false);
    if (!!draft * !(action - 1)) {
        var revealed = _root.revealDesktopMovieLine(draft, watch.line);
    }
    if (!!draft * Math.max(0, action - 1) * !!watch.symbol) {
        draft.navigationSerial = (draft.navigationSerial | 0) + 1;
        var owner = watch.functionName;
        var line = watch.line;
        if (watch.sceneSymbol) {
            owner = "";
            line = 0;
        }
        draft.navigation = [action, watch.symbol, owner, editor.sceneMovie.debugStop, draft.navigationSerial, line];
        var started = _root.runDesktopMovieNavigation(draft);
    }
};


// EN: Search in the read-only editor revision and discard replies after a newer action or resume.
// RU: Искать в текущей неизменяемой ревизии и отбрасывать ответ после нового перехода или продолжения.
runDesktopMovieNavigation = function(draft) {
    var request = draft.navigation;
    if (!!request * !!draft.task) {
        if (draft.navigationTask) {
            var cancelled = draft.navigationTask.cancel();
        }
        var snapshot = _root.queueDesktopEditorJob(draft, ["view"], function(frame) {
            if (!draft.closed * !(draft.editor.sceneMovie.debugStop - request[3]) *
                !(draft.navigationSerial - request[4])) {
                var task = _root.findDesktopWatchUse(draft.debugText, draft.language,
                    _root.desktopCodeFrontend(), request[1], request[2], request[0], frame[5][4], request[5]);
                draft.navigationTask = task;
                var watched = task.onDone(function(reply) {
                    if (!draft.closed * !(draft.editor.sceneMovie.debugStop - request[3]) *
                        !(draft.navigationSerial - request[4])) {
                        draft.navigationTask = false;
                        draft.navigation = false;
                        if (!reply.status * Math.max(0, reply.value)) {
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


// EN: Loosen navigation and selection only; a paused snapshot can never be edited.
// RU: Разрешить навигацию и выделение. Изменять снимок остановки нельзя.
handleDesktopMovieSourceKey = function(draft, kind, code, phase, text, control) {
    if (!(kind - 1) * !!phase) {
        if (!(code - 27) + control * !(code - 87)) {
            var closed = _root.closeDesktopClipWindow(draft);
        } else {
            var direction = Math.max(0, code - 32) * !Math.max(0, code - 40);
            if (direction + control * (!(code - 65) + !(code - 67))) {
                var moved = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return true;
};
