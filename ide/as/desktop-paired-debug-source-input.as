// Copyright (c) 2026 bhgv
// EN: Route debugger source gutters, symbol context commands and delayed value tips.
// RU: Обрабатывать поле точек, команды символов и подсказки значений в исходнике.

desktopDebugTip = false; // Pending or visible value at one owned source viewport.
desktopDebugSourceMenu = false; // Menu anchored to one editor and one copied stop.


// EN: Resolve the selected stop for an active debugger source window.
// RU: Найти выбранную остановку для активного окна исходника отладчика.
desktopDebugSourceWatch = function(editor) {
    var watch = false;
    if (editor.debugGroup.remote) {
        var attached = editor.debugGroup.owner;
        if (attached.ready && attached.path == editor.path) {
            watch = attached;
        }
    } else {
        if (editor.debugSource) {
            watch = editor.editor.movieWatch;
            if (watch && watch.unit != editor.debugUnit) {
                watch = false;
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
    if (tip.clip && !tip.editor.closed) {
        var removed = tip.clip.removeMovieClip();
        var shown = _root.presentDesktopEditor(tip.editor.pane);
    }
};


// EN: Paint one short copied value near its source word after a stationary hover.
// RU: Показать скопированное значение рядом со словом после остановки указателя.
paintDesktopDebugTip = function(tip) {
    var editor = tip.editor;
    var watch = _root.desktopDebugSourceWatch(editor);
    if (!editor.closed && watch.ready && editor.frame &&
        tip.stop == watch.serial && tip.base == editor.frame[5][0] && tip.revision == editor.frame[6]) {
        var pane = editor.pane;
        tip.clip = _root.paintDesktopTooltip(pane, "debugValueTip", 27, tip.label, tip.x, tip.y);
        var shown = _root.presentDesktopEditor(pane);
    }
};


// EN: Track a hover from the native pointer offer and replace the old tip on motion.
// RU: Следить за положением из нативного события и заменять подсказку при движении.
hoverDesktopDebugSource = function(editor, x, y) {
    var watch = _root.desktopDebugSourceWatch(editor);
    var tip = desktopDebugTip;
    var found = false;
    if (watch.ready && editor.frame && !editor.closed && !desktopDebugSourceMenu) {
        var scalar = editor.pane.getTextScalarAtPoint(2, x, y);
        if (scalar >= 0) {
            var word = _root.desktopDebugSourceWord(editor, scalar);
            if (word) {
                var path = _root.desktopDebugWordPath(watch, word);
                if (path) {
                    var same = tip && tip.stop == watch.serial && tip.offset == word[2] &&
                        tip.base == editor.frame[5][0] && tip.revision == editor.frame[6] &&
                        tip.pane._dragRasterKey == editor.pane._dragRasterKey;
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


// EN: Allow authored points before launch and require a live owner for debugger source tabs.
// RU: Разрешить точки в авторском коде до запуска, а во вкладках отладки проверять владельца.
desktopDebugSourceCanBreak = function(editor) {
    var group = editor.debugGroup;
    var supported = !!editor.debugUnit;
    if (group.remote) {
        supported = group.owner == desktopWatch && (desktopDebugMenuAttached || group.owner.avm1 || desktopDisTasks);
    }
    if (group && !group.remote) {
        var owner = group.owner;
        supported = supported && owner.movieSourceGroup == group &&
            !!owner.sceneDebug && !!owner.sceneMovie;
    }
    return supported;
};


// EN: Update the exact source line using the owning session's breakpoint path.
// RU: Изменить точку на строке через владельца отладочной сессии.
changeDesktopDebugSourcePoint = function(editor, line, action, toggle) {
    var changed = false;
    if (line > 0 && !editor.closed && _root.desktopDebugSourceCanBreak(editor)) {
        if (!editor.debugGroup.remote) {
            var point = _root.putDesktopMoviePoint(editor.editor, editor.debugUnit, line, action == 43, toggle);
            var markers = _root.paintDesktopBreakpoints(editor);
            var shown = _root.presentDesktopEditor(editor.pane);
        } else {
            if (toggle) {
                var active = _root.desktopBreakpointLines(editor.path);
                action = 43;
                if (active["l" + line]) {
                    action = 44;
                }
            }
            var sent = desktopChromeCommands.push([1, action, "line " + line + " " + editor.path]);
        }
        changed = true;
    }
    return changed;
};


// EN: Obtain the caret line from the editor that still owns the tab.
// RU: Получить строку курсора из редактора, которому ещё принадлежит вкладка.
requestDesktopDebugCaretPoint = function(editor, action, toggle) {
    var queued = _root.queueDesktopEditorJob(editor, ["breakPoint"], function(point) {
        if (editor.debugGroup.active == editor) {
            var changed = _root.changeDesktopDebugSourcePoint(editor, point[2], action, toggle);
        }
    }, false);
};


// EN: Toggle the breakpoint at the exact visible gutter row.
// RU: Переключить точку останова на видимой строке поля точек.
toggleDesktopDebugGutter = function(editor, x, y) {
    var gutter = editor.pane.lineNumbers;
    var point = _root.desktopCodeLocal(editor.pane, x, y);
    var within = gutter && point.x >= gutter._x - 3 && point.x < gutter._x + gutter._width &&
        point.y >= gutter._y && point.y < gutter._y + gutter.textHeight + 4;
    return within && _root.changeDesktopDebugSourcePoint(editor, _root.desktopDebugHitLine(editor, x, y), 43, true);
};
