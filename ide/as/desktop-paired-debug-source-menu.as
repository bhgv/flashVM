// Copyright (c) 2026 bhgv
// EN: Present source symbol navigation, help and Watch actions on the stopped view.
// RU: Показывать переходы, справку и команды Watch для символа исходника.


// EN: Retire an open context menu without retaining its old source viewport.
// RU: Удалить контекстное меню без удержания прежнего вида исходника.
clearDesktopDebugSourceMenu = function() {
    var menu = desktopDebugSourceMenu;
    desktopDebugSourceMenu = false;
    if (menu.clip && !menu.editor.closed) {
        var removed = menu.clip.removeMovieClip();
        var shown = _root.presentDesktopEditor(menu.editor.pane);
    }
};


// EN: Jump only within the indexed revision, or open the existing built-in help panel.
// RU: Перейти только в индексированной ревизии либо открыть штатную справку.
runDesktopDebugSourceAction = function(editor, word, definition, builtin) {
    if (definition) {
        var queued = _root.queueDesktopEditorJob(editor, ["tagJump", editor.codeTagRevision, definition[4]], false);
    } else {
        if (builtin) {
            var opened = _root.showDesktopCodeHelp(editor, builtin);
        } else {
            var warned = _root.desktopEditorError(editor, "No definition for " + word[0]);
        }
    }
};


// EN: Put source navigation, Watch and the editor on a single line context menu.
// RU: Объединить переход, Watch и редактор в контекстном меню строки.
openDesktopDebugSourceMenu = function(editor, watch, path, word, definition, builtin, x, y) {
    var pane = editor.pane;
    var point = _root.desktopCodeLocal(pane, x, y);
    var clip = pane.createEmptyMovieClip("debugSourceMenu", 26);
    var width = Math.min(174, pane._hitWidth - 8);
    var row = 0;
    if (word && (definition || builtin)) {
        var caption = "Go to definition";
        if (!definition) {
            caption = "Help";
        }
        var jump = _root.paintDesktopSVGSceneButton(clip, 1, caption, [0, row, width, 22], false);
        row = row + 22;
    }
    if (path) {
        var pin = _root.paintDesktopSVGSceneButton(clip, 2, "Add to Watch", [0, row, width, 22], false);
        row = row + 22;
    }
    var edit = _root.paintDesktopSVGSceneButton(clip, 3, "Show in editor", [0, row, width, 22], false);
    var line = _root.desktopDebugHitLine(editor, x, y);
    if (line && (editor.debugUnit || editor.debugGroup.owner.avm1)) {
        row = row + 22;
        var condition = _root.paintDesktopSVGSceneButton(clip, 4, "Breakpoint condition…", [0, row, width, 22], false);
    }
    clip._x = Math.max(4, Math.min(pane._hitWidth - width - 4, point.x));
    clip._y = Math.max(26, Math.min(pane._hitHeight - row - 26, point.y));
    desktopDebugSourceMenu = [word, definition, builtin, path, watch, watch.serial, editor.frame[6]];
    desktopDebugSourceMenu.editor = editor;
    desktopDebugSourceMenu.clip = clip;
    desktopDebugSourceMenu.line = line;
    var shown = _root.presentDesktopEditor(pane);
};


// EN: Resolve the selected visible row even if the click is past the source text.
// RU: Найти выбранную видимую строку, даже если нажатие правее текста.
desktopDebugHitLine = function(editor, x, y) {
    var pane = editor.pane;
    var gutter = pane.lineNumbers;
    var point = _root.desktopCodeLocal(pane, x, y);
    point.x = gutter._x + gutter._width - 3;
    var mapped = pane.localToGlobal(point);
    var near = pane.getTextScalarAtPoint(3, point.x, point.y);
    var line = 0;
    if (near >= 0) {
        var rows = gutter.text.split("\n");
        var at = gutter.text.substr(0, near).split("\n").length - 1;
        line = rows[at] * 1;
    } else {
        var scalar = pane.getTextScalarAtPoint(2, x, y);
        if (scalar >= 0) {
            var text = editor.frame[2];
            line = (editor.frame[7] | 0) + text.substr(0, text.scalarOffset(scalar)).split("\n").length - 1;
        }
    }
    return line;
};


// EN: Choose a command using only the stop and revision from which it was opened.
// RU: Выбрать команду для остановки и ревизии, где было открыто меню.
chooseDesktopDebugSourceMenu = function(menu, hit) {
    var editor = menu.editor;
    var watch = _root.desktopDebugSourceWatch(editor);
    var cleared = _root.clearDesktopDebugSourceMenu();
    if (!editor.closed && editor.frame && editor.frame[6] == menu[6]) {
        if (hit == 3 && menu.line) {
            var opened = _root.openDesktopDebugSourceEditor(editor, menu.line);
        }
        if (hit == 4 && menu.line) {
            var condition = _root.openDesktopDebugCondition(editor, menu.line);
        }
        if (hit == 1) {
            var run = _root.runDesktopDebugSourceAction(editor, menu[0], menu[1], menu[2]);
        }
        if (hit == 2 && watch.ready && watch.serial == menu[5] && watch.paths[menu[3]] &&
            _root.showDesktopWatchPin(watch, menu[3])) {
            if (watch.localEditor) {
                var opened = _root.openDesktopMovieWatch(watch.localEditor);
                var pane = watch.window.pane;
                var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
                var shown = _root.presentDesktopEditor(pane, true);
            } else {
                var painted = _root.paintDesktopWatch();
                var shown = _root.presentDesktopEditor(_root.desktopRootWindow(watch.slot));
            }
        }
    }
};


// EN: Apply a click from the source pane or its open context menu.
// RU: Обработать нажатие в исходнике или его открытом контекстном меню.
routeDesktopDebugSourcePress = function(editor, kind, button, phase, x, y) {
    var handled = false;
    var down = kind == 2 && phase == 2;
    var primary = button == 1;
    var secondary = button == 4;
    if (down && primary) {
        handled = _root.pressDesktopDebugCondition(editor, x, y);
    }
    if (down && !handled) {
        var menu = desktopDebugSourceMenu;
        var cleared = _root.clearDesktopDebugTip();
        if (menu) {
            var hit = menu.clip.getChildDepthAtPoint(x, y);
            if (primary && hit) {
                var choice = _root.chooseDesktopDebugSourceMenu(menu, hit);
                handled = true;
            } else {
                var closed = _root.clearDesktopDebugSourceMenu();
            }
        }
        if (!handled && !editor.closed && editor.frame) {
            var control = hostInput.get("control");
            var source = !!editor.debugSource;
            if (primary && !control && (source || editor.debugUnit)) {
                handled = _root.toggleDesktopDebugGutter(editor, x, y);
            }
            if (!handled && source && (secondary || (primary && control))) {
                handled = _root.pressDesktopDebugWord(editor, secondary, x, y);
            }
        }
    }
    return handled;
};


// EN: Resolve a source word and either follow it or offer it as a Watch path.
// RU: Определить слово исходника и перейти по нему либо предложить его для Watch.
pressDesktopDebugWord = function(editor, secondary, x, y) {
    var scalar = editor.pane.getTextScalarAtPoint(2, x, y);
    var word = false;
    var definition = false;
    var builtin = false;
    var path = "";
    var handled = false;
    var watch = _root.desktopDebugSourceWatch(editor);
    if (scalar >= 0) {
        word = _root.desktopDebugSourceWord(editor, scalar);
        if (word) {
            definition = _root.desktopDebugWordDeclaration(editor, word);
            if (!definition) {
                builtin = _root.desktopDebugWordHelp(editor, word);
            }
            if (watch.ready) {
                path = _root.desktopDebugWordPath(watch, word);
            }
        }
    }
    if (secondary && (word || _root.desktopDebugHitLine(editor, x, y))) {
        var focused = _root.focusDesktopCodePane(editor);
        var opened = _root.openDesktopDebugSourceMenu(editor, watch, path, word, definition, builtin, x, y);
        handled = true;
    } else {
        if (word && !secondary) {
            var focused = _root.focusDesktopCodePane(editor);
            var run = _root.runDesktopDebugSourceAction(editor, word, definition, builtin);
            handled = true;
        }
    }
    return handled;
};
