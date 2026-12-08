// Copyright (c) 2026 bhgv
// EN: Route debugger source gutters, symbol context commands and delayed value tips.
// RU: Обрабатывать поле точек, команды символов и подсказки значений в исходнике.

desktopDebugTip = false; // Pending or visible value at one owned source viewport.
desktopDebugSourceMenu = false; // Menu anchored to one editor and one copied stop.


// EN: Resolve the selected stop for an active debugger source window.
// RU: Найти выбранную остановку для активного окна исходника отладчика.
desktopDebugSourceWatch = function(editor) {
    var watch = false;
    if (editor.debugSource) {
        watch = editor.editor.movieWatch;
        if (watch.unit - editor.debugUnit) {
            watch = false;
        }
    } else {
        if (!!editor.debugInspect * !!editor.path * !!desktopWatch.ready) {
            var path = _root.desktopBreakpointPath(editor.path);
            var expected = _root.desktopBreakpointPath(desktopWatch.path);
            if (!path.indexOf(expected) * !(path.length - expected.length)) {
                watch = desktopWatch;
            }
        }
    }
    return watch;
};


// EN: Remove the pending or visible tip once its source or stop changes.
// RU: Удалить ожидающую или видимую подсказку при смене исходника либо остановки.
clearDesktopDebugTip = function() {
    var tip = desktopDebugTip;
    desktopDebugTip = false;
    if (tip.timer) {
        var cancelled = clearTimeout(tip.timer);
    }
    if (!!tip.clip * !tip.editor.closed) {
        var removed = tip.clip.removeMovieClip();
        var shown = _root.presentDesktopEditor(tip.editor.pane);
    }
};


// EN: Paint one short copied value near its source word after a stationary hover.
// RU: Показать скопированное значение рядом со словом после остановки указателя.
paintDesktopDebugTip = function(tip) {
    var editor = tip.editor;
    var watch = _root.desktopDebugSourceWatch(editor);
    if (!editor.closed * !!watch.ready * !!editor.frame *
        !(tip.stop - watch.serial) * !(tip.base - editor.frame[5][0]) * !(tip.revision - editor.frame[6])) {
        var pane = editor.pane;
        var width = Math.min(290, pane._hitWidth - 8);
        var point = _root.desktopCodeLocal(pane, tip.x, tip.y);
        var clip = pane.createEmptyMovieClip("debugValueTip", 27);
        clip._x = Math.max(4, Math.min(pane._hitWidth - width - 4, point.x + 14));
        clip._y = Math.max(26, Math.min(pane._hitHeight - 24, point.y + 17));
        var fill = _root.paintDesktopSVGRect(clip, 0, 0, width, 21, 16773827);
        var label = _root.desktopCodeText(clip, "value", 1, 4, 2, width - 8, 17, 2110501);
        label.text = tip.label;
        tip.clip = clip;
        var shown = _root.presentDesktopEditor(pane);
    }
};


// EN: Track a hover from the native pointer offer and replace the old tip on motion.
// RU: Следить за положением из нативного события и заменять подсказку при движении.
hoverDesktopDebugSource = function(editor, x, y) {
    var watch = _root.desktopDebugSourceWatch(editor);
    var tip = desktopDebugTip;
    var found = false;
    if (!!watch.ready * !!editor.frame * !editor.closed * !desktopDebugSourceMenu) {
        var scalar = editor.pane.getTextScalarAtPoint(2, x, y);
        if (scalar + 1) {
            var word = _root.desktopDebugSourceWord(editor, scalar);
            if (word) {
                var path = _root.desktopDebugWordPath(watch, word);
                if (path) {
                    var same = !!tip * !(tip.stop - watch.serial) * !(tip.offset - word[2]) *
                        !(tip.base - editor.frame[5][0]) * !(tip.revision - editor.frame[6]) *
                        !(tip.pane._dragRasterKey - editor.pane._dragRasterKey);
                    if (!same) {
                        var cleared = _root.clearDesktopDebugTip();
                        var current = watch.paths[path];
                        var next = [];
                        next.editor = editor;
                        next.pane = editor.pane;
                        next.stop = watch.serial;
                        next.offset = word[2];
                        next.base = editor.frame[5][0];
                        next.revision = editor.frame[6];
                        next.x = x;
                        next.y = y;
                        next.label = current[1] + " = " +
                            _root.desktopWatchValue(current[0], watch.formats[current[2] + "/" + path]);
                        desktopDebugTip = next;
                        next.timer = setTimeout(function() {
                            next.timer = false;
                            var shown = _root.paintDesktopDebugTip(next);
                        }, 420);
                    }
                    found = true;
                }
            }
        }
    }
    if (!found) {
        var cleared = _root.clearDesktopDebugTip();
    }
    return found;
};


// EN: Toggle the exact visible gutter row in the movie or attached Flash target.
// RU: Переключить показанную строку в ролике либо подключённой Flash VM.
toggleDesktopDebugGutter = function(editor, x, y) {
    var handled = false;
    var gutter = editor.pane.lineNumbers;
    var point = _root.desktopCodeLocal(editor.pane, x, y);
    var within = Math.max(0, point.x - gutter._x + 3) * Math.max(0, gutter._x + gutter._width - point.x) *
        !Math.max(0, gutter._y - point.y) * Math.max(0, gutter._y + gutter.textHeight + 4 - point.y);
    if (within) {
        var near = editor.pane.getTextScalarAtPoint(3, Math.max(x, x + gutter._x + 1 - point.x), y);
        var rows = gutter.text.split("\n");
        var at = gutter.text.substr(0, near).split("\n").length - 1;
        var line = rows[at] * 1;
        if ((near + 1) * line) {
            if (editor.debugUnit) {
                var changed = _root.putDesktopMoviePoint(editor.editor, editor.debugUnit, line, false, true);
                var markers = _root.paintDesktopBreakpoints(editor);
                var shown = _root.presentDesktopEditor(editor.pane);
            } else {
                if (desktopWatch.avm1) {
                    var active = _root.desktopBreakpointLines(editor.path);
                    var command = 43 + !!active["l" + line];
                    var target = _root.desktopEditorWord(editor.slot) + _root.desktopEditorWord(editor.instance);
                    var sent = desktopChromeCommands.push([1, command, target + _root.desktopEditorWord(line)]);
                }
            }
            handled = !!editor.debugUnit + !!desktopWatch.avm1;
        }
    }
    return handled;
};
