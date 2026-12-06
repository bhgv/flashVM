// Copyright (c) 2026 bhgv
// EN: Request, navigate and accept a revision-checked completion list.
// RU: Запрашивать, прокручивать и принимать варианты с проверкой ревизии.


// EN: Expire the current request and optionally latch Escape for this editor revision.
// RU: Снять текущий запрос и при необходимости запомнить Escape для этой ревизии.
closeDesktopCodeCompletion = function(editor, mute) {
    if (!editor.completionSerial) {
        editor.completionSerial = 0;
    }
    editor.completionSerial = editor.completionSerial + 1;
    if (editor.completionTask) {
        var stopped = editor.completionTask.cancel();
        editor.completionTask = false;
    }
    var shown = !!editor.codePopup;
    editor.codePopup = false;
    if (!!desktopCodeScroll * !!shown) {
        desktopCodeScroll = false;
    }
    if (mute * !!editor.frame) {
        editor.completionMuted = editor.frame[6] + 1;
    }
    if (shown * !editor.closed) {
        var updated = _root.paintDesktopCodeCompletion(editor);
        var presented = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Derive a visible prefix and request a filtered list off the display owner.
// RU: Вывести видимый префикс и запросить фильтрацию вне потока показа.
refreshDesktopCodeCompletion = function(editor, explicit) {
    var frame = editor.frame;
    if (!!frame * !!editor.language * editor.focused * !editor.closed) {
        var prefix = _root.desktopCodePrefix(frame);
        var changed = editor.completionMuted - frame[6] - 1;
        if (!editor.completionMuted) {
            changed = 1;
        }
        var selected = frame[5][4] - frame[5][5];
        if (!selected * (explicit + changed * (prefix[0].length + prefix[1].length)) * (frame[5][2] + 1)) {
            var old = _root.closeDesktopCodeCompletion(editor, false);
            var serial = editor.completionSerial;
            var tags = editor.codeTags;
            var imports = editor.codeIncludes;
            if (!tags) {
                tags = [];
                imports = [];
            }
            var catalog = _root.desktopCodeBuiltins(editor.language);
            var task = _root.findDesktopCodeCompletions(prefix, [tags, imports, catalog, editor.path],
                [_root.desktopCodeResolveOwner, _root.desktopCodeMatchesOwner, _root.desktopCodePushCandidate,
                    _root.desktopCodeEncodeRows],
                editor.language);
            editor.completionTask = task;
            var watched = task.onDone(function(reply) {
                if (!editor.closed * editor.focused * !(editor.completionSerial - serial)) {
                    editor.completionTask = false;
                    if (!reply.status * !!reply.value.length * !(editor.frame[6] - frame[6]) *
                        !(editor.frame[5][4] - prefix[3])) {
                        var popup = [];
                        popup.rows = _root.desktopCodeDecodeRows(reply.value, 5, "00000");
                        popup.prefix = prefix;
                        popup.revision = frame[6];
                        popup.top = 0;
                        popup.selected = 0;
                        editor.codePopup = popup;
                        var drawn = _root.paintDesktopCodeCompletion(editor);
                        var shown = _root.presentDesktopEditor(editor.pane);
                    }
                }
            });
        }
    }
};


// EN: Move the highlighted row, revealing it within the existing page.
// RU: Переместить выделенную строку и показать её в текущей странице.
selectDesktopCodeChoice = function(editor, delta) {
    var popup = editor.codePopup;
    popup.selected = Math.max(0, Math.min(popup.rows.length - 1, popup.selected + delta));
    popup.top = Math.max(popup.selected - popup.page + 1, Math.min(popup.top, popup.selected));
    var drawn = _root.paintDesktopCodeCompletion(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Replace exactly the prefix against which this candidate was resolved.
// RU: Заменить ровно тот префикс, по которому был найден вариант.
acceptDesktopCodeChoice = function(editor, at) {
    var popup = editor.codePopup;
    var row = popup.rows[at];
    if (row) {
        var sent = _root.queueDesktopEditorJob(editor,
            ["complete", popup.revision, popup.prefix[2], popup.prefix[3], row[4]], false);
        var closed = _root.closeDesktopCodeCompletion(editor, true);
        editor.completionMuted = popup.revision + 2;
    }
};


// EN: Handle Ctrl+Space and only those navigation keys captured by the popup.
// RU: Обработать Ctrl+Пробел и только клавиши, захваченные списком.
handleDesktopCodeCompletionKey = function(editor, kind, code, phase, control) {
    var handled = false;
    if (!(kind - 1) * phase * !!editor) {
        if (control * !(code - 32)) {
            var requested = _root.refreshDesktopCodeCompletion(editor, true);
            handled = true;
        } else {
            var popup = editor.codePopup;
            if (popup) {
                if (!(code - 27)) {
                    var dismissed = _root.closeDesktopCodeCompletion(editor, true);
                    handled = true;
                }
                if (!control * (!(code - 13) + !(code - 9))) {
                    var chosen = _root.acceptDesktopCodeChoice(editor, popup.selected);
                    handled = true;
                }
                if (!(code - 38) + !(code - 40) + !(code - 33) + !(code - 34)) {
                    var delta = !(code - 40) - !(code - 38) + popup.page * (!(code - 34) - !(code - 33));
                    var moved = _root.selectDesktopCodeChoice(editor, delta);
                    handled = true;
                }
            }
        }
    }
    return handled;
};
