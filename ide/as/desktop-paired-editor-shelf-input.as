// Copyright (c) 2026 bhgv
// EN: Dispatch selection, expansion, insertion and help gestures from the code shelf.
// RU: Обрабатывать выбор, раскрытие, вставку и справку по жестам на полке кода.


// EN: Convert a stage hit to a clip's coordinates.
// RU: Перевести точку на сцене в координаты клипа.
desktopCodeLocal = function(clip, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var converted = clip.globalToLocal(point);
    return point;
};


// EN: Repaint a changed selection or expansion using the existing editor pane.
// RU: Перерисовать изменившийся выбор либо раскрытие в текущем окне редактора.
updateDesktopCodeShelf = function(editor, rebuild) {
    if (rebuild) {
        editor.codeRows = false;
    }
    var drawn = _root.paintDesktopCodeShelf(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Expand a parent, insert a library name on double click, or jump to a tag.
// RU: Раскрыть родителя, вставить имя библиотеки двойным кликом либо перейти к тегу.
chooseDesktopCodeShelfRow = function(editor, at, x, time) {
    var row = editor.codeRows[at];
    if (!!row * !row[5]) {
        editor.codeSelected = at;
        var edge = 13 + Math.min(3, row[2]) * 8;
        if (row[3] * Math.max(0, edge - x)) {
            if (editor.codeTab) {
                editor.codeOpened[row[1]] = !row[4];
            } else {
                editor.codeClosed[row[1]] = !!row[4];
            }
            editor.codeTap = false;
            var expanded = _root.updateDesktopCodeShelf(editor, true);
        } else {
            var previous = editor.codeTap;
            var double = !!previous * !(previous[0] - at) * !Math.max(0, time - previous[1] - 360);
            editor.codeTap = [at, time];
            if (double) {
                editor.codeTap = false;
                if (editor.codeTab) {
                    var spelling = row[0][0];
                    if (!editor.language.indexOf("as") * !!row[0][2]) {
                        spelling = row[0][5];
                    }
                    var inserted = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, spelling], false);
                } else {
                    var jumped = _root.queueDesktopEditorJob(editor,
                        ["tagJump", editor.codeTagRevision, row[0][4]], false);
                }
            }
            var highlighted = _root.updateDesktopCodeShelf(editor, false);
        }
    }
};


// EN: Cancel long tap when it leaves the original point or the contact ends.
// RU: Снять долгий тап при уходе из исходной точки либо окончании контакта.
observeDesktopCodeHold = function(kind, code, phase, x, y) {
    var hold = desktopCodeHold;
    if (hold) {
        var motion = Math.max(0, Math.abs(hold.x - x) + Math.abs(hold.y - y) - 7);
        if (!(kind - 2) * (motion + !(phase - 3)) + !(kind - 8) * !(code - 6) + !(kind - 5)) {
            var stopped = clearTimeout(hold.timer);
            desktopCodeHold = false;
        }
    }
};


// EN: Open the same library menu after a stationary touch, with no synthetic double click.
// RU: Открыть то же меню библиотеки при удержании пальца без двойного клика.
holdDesktopCodeShelfRow = function(editor, entry, x, y) {
    var hold = [];
    hold.x = x;
    hold.y = y;
    hold.timer = setTimeout(function() {
        desktopCodeHold = false;
        if (!editor.closed * !!editor.pane * editor.codeTab) {
            editor.codeTap = false;
            var menu = _root.showDesktopCodeMenu(editor, entry, x, y);
        }
    }, 500);
    desktopCodeHold = hold;
};


// EN: Consume a shelf hit locally, allowing the rest of the pane to edit normally.
// RU: Принять попадание на полке. Остальная часть окна работает как редактор.
routeDesktopCodeShelf = function(editor, kind, code, phase, x, y) {
    var shelf = editor.pane.codeShelf;
    var handled = false;
    if (shelf) {
        var point = _root.desktopCodeLocal(shelf, x, y);
        var inside = !Math.max(0, 0 - point.x) * !Math.max(0, point.x - shelf._hitWidth) *
            !Math.max(0, 0 - point.y) * !Math.max(0, point.y - shelf._hitHeight);
        if (inside) {
            var primary = !(kind - 2) * !(code - 1) * !(phase - 2);
            var secondary = !(kind - 2) * !(code - 4) * !(phase - 2);
            if (!(kind - 3) * !hostInput.get("control")) {
                var wheel = hostInput.get("wheel");
                var count = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                editor.codeTop = editor.codeTop + count * (1 - 2 * !!Math.max(0, wheel));
                var scrolled = _root.updateDesktopCodeShelf(editor, false);
                handled = true;
            }
            if (primary + secondary) {
                var focused = _root.focusDesktopCodePane(editor);
                var search = primary && _root.pressDesktopSymbolSearch(editor.codeFinder, x, y);
                if (!search) {
                    var tab = shelf.tabs.getChildDepthAtPoint(x, y);
                    if (tab * primary) {
                        editor.codeTab = tab - 1;
                        editor.codeSelected = 0 - 1;
                        editor.codeTop = 0;
                        editor.codeTap = false;
                        var rebuilt = _root.updateDesktopCodeShelf(editor, true);
                    } else {
                        var depth = shelf.rows.getChildDepthAtPoint(x, y);
                        if (depth) {
                            var at = editor.codeTop + depth - 1;
                            var row = editor.codeRows[at];
                            if (primary) {
                                var chosen = _root.chooseDesktopCodeShelfRow(editor, at, point.x, hostInput.get("timeMs"));
                            }
                            if (editor.codeTab * !!row * !row[5]) {
                                if (secondary) {
                                    editor.codeSelected = at;
                                    var chosen = _root.updateDesktopCodeShelf(editor, false);
                                    var menu = _root.showDesktopCodeMenu(editor, row[0], x, y);
                                }
                                if (primary * hostInput.get("fromTouch")) {
                                    var held = _root.holdDesktopCodeShelfRow(editor, row[0], x, y);
                                }
                            }
                        }
                    }
                }
                handled = true;
            }
        }
    }
    return handled;
};
