// Copyright (c) 2026 bhgv
// EN: Present source symbol navigation, help and Watch actions on the stopped view.
// RU: Показывать переходы, справку и команды Watch для символа исходника.


// EN: Retire an open context menu without retaining its old source viewport.
// RU: Удалить контекстное меню без удержания прежнего вида исходника.
clearDesktopDebugSourceMenu = function() {
    var menu = desktopDebugSourceMenu;
    desktopDebugSourceMenu = false;
    if (!!menu.clip * !menu.editor.closed) {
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


// EN: Place a two-command menu beside a copied source variable.
// RU: Поставить меню двух команд рядом со скопированной переменной исходника.
openDesktopDebugSourceMenu = function(editor, watch, path, word, definition, builtin, x, y) {
    var pane = editor.pane;
    var point = _root.desktopCodeLocal(pane, x, y);
    var clip = pane.createEmptyMovieClip("debugSourceMenu", 26);
    var width = Math.min(154, pane._hitWidth - 8);
    clip._x = Math.max(4, Math.min(pane._hitWidth - width - 4, point.x));
    clip._y = Math.max(26, Math.min(pane._hitHeight - 48, point.y));
    var caption = "Go to definition";
    if (!definition * !!builtin) {
        caption = "Help";
    }
    var jump = _root.paintDesktopSVGSceneButton(clip, 1, caption, [0, 0, width, 22], false);
    var watchButton = _root.paintDesktopSVGSceneButton(clip, 2, "Add to Watch", [0, 22, width, 22], false);
    desktopDebugSourceMenu = [word, definition, builtin, path, watch, watch.serial, editor.frame[6]];
    desktopDebugSourceMenu.editor = editor;
    desktopDebugSourceMenu.clip = clip;
    var shown = _root.presentDesktopEditor(pane);
};


// EN: Choose a command using only the stop and revision from which it was opened.
// RU: Выбрать команду для остановки и ревизии, где было открыто меню.
chooseDesktopDebugSourceMenu = function(menu, hit) {
    var editor = menu.editor;
    var watch = _root.desktopDebugSourceWatch(editor);
    var cleared = _root.clearDesktopDebugSourceMenu();
    if (!editor.closed * !(editor.frame[6] - menu[6])) {
        if (!(hit - 1)) {
            var run = _root.runDesktopDebugSourceAction(editor, menu[0], menu[1], menu[2]);
        }
        if (!(hit - 2) * !!watch.ready * !(watch.serial - menu[5]) * !!watch.paths[menu[3]]) {
            if (!_root.desktopWatchIsPinned(watch, menu[3])) {
                var pinned = _root.toggleDesktopWatchPin(watch, menu[3]);
            }
            watch.mode = 2;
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
    var down = !(kind - 2) * !(phase - 2);
    var primary = !(button - 1);
    var secondary = !(button - 4);
    if (down) {
        var menu = desktopDebugSourceMenu;
        var cleared = _root.clearDesktopDebugTip();
        if (menu) {
            var hit = menu.clip.getChildDepthAtPoint(x, y);
            if (primary * !!hit) {
                var choice = _root.chooseDesktopDebugSourceMenu(menu, hit);
                handled = true;
            } else {
                var closed = _root.clearDesktopDebugSourceMenu();
            }
        }
        if (!handled * !editor.closed * !!editor.frame) {
            var control = hostInput.get("control");
            var source = !!editor.debugSource + !!editor.debugInspect;
            if (primary * !control * (source + !!editor.debugUnit)) {
                handled = _root.toggleDesktopDebugGutter(editor, x, y);
            }
            if (!handled * source * (secondary + primary * control)) {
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
    var handled = false;
    if (scalar + 1) {
        var word = _root.desktopDebugSourceWord(editor, scalar);
        if (word) {
            var focused = _root.focusDesktopCodePane(editor);
            var definition = _root.desktopDebugWordDeclaration(editor, word);
            var builtin = false;
            if (!definition) {
                builtin = _root.desktopDebugWordHelp(editor, word);
            }
            var watch = _root.desktopDebugSourceWatch(editor);
            var path = "";
            if (watch.ready) {
                path = _root.desktopDebugWordPath(watch, word);
            }
            if (secondary * !!path) {
                var opened = _root.openDesktopDebugSourceMenu(editor, watch, path, word, definition, builtin, x, y);
            } else {
                var run = _root.runDesktopDebugSourceAction(editor, word, definition, builtin);
            }
            handled = true;
        }
    }
    return handled;
};
