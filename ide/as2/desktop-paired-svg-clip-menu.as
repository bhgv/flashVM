// Copyright (c) 2026 bhgv
// EN: Present the selected SVG artwork's local context commands.
// RU: Показывать локальные контекстные команды выделения SVG.


// EN: Remove the live menu. Advancing the ticket rejects a late selection reply.
// RU: Снять меню. Новый билет отклоняет опоздавший ответ выделения.
closeDesktopSVGClipMenu = function(repaint) {
    desktopClipMenuTicket = desktopClipMenuTicket + 1;
    var menu = desktopClipMenu;
    desktopClipMenu = false;
    if (menu) {
        var removed = menu.pane.removeMovieClip();
        if (repaint) {
            var shown = _root.presentDesktopEditor();
        }
    }
};


// EN: Draw context commands for each source profile in the same style as the scene controls.
// RU: Нарисовать команды для каждого профиля в стиле кнопок палитры.
paintDesktopSVGClipMenu = function(editor, x, y) {
    var layer = _root.desktopScenePaletteLayer();
    var pane = layer.createEmptyMovieClip("clipContext", Math.max(1, layer.getNextHighestDepth()));
    var width = 164;
    var height = 94;
    pane._x = Math.max(3, Math.min(x, desktopFrontWidth - width - 3));
    pane._y = Math.max(3, Math.min(y, desktopFrontHeight - height - 3));
    var skin = _root.drawDesktopChromeItem(pane, 1, 1, [0, 0, width, height], 4, "", true);
    var commands = pane.createEmptyMovieClip("commands", 2);
    var as1 = _root.paintDesktopSVGSceneButton(commands, 1, "Редактор кода AS1", [5, 4, width - 8, 20], false);
    var as2 = _root.paintDesktopSVGSceneButton(commands, 2, "Редактор кода AS2", [5, 26, width - 8, 20], false);
    var as3 = _root.paintDesktopSVGSceneButton(commands, 3, "Редактор кода AS3", [5, 48, width - 8, 20], false);
    var group = _root.paintDesktopSVGSceneButton(commands, 4, "В MovieClip", [5, 70, width - 8, 20], false);
    var menu = [];
    menu.editor = editor;
    menu.pane = pane;
    menu.commands = commands;
    desktopClipMenu = menu;
    var shown = _root.presentDesktopEditor();
};


// EN: Ask the SVG worker to pick the hit while preserving a selected group.
// RU: Запросить попадание в потоке SVG с сохранением выделенной группы.
openDesktopSVGClipMenu = function(editor, x, y) {
    var closed = _root.closeDesktopSVGClipMenu(true);
    if (!!editor.frame * !editor.closed * !editor.sceneTesting * !editor.frameDraft) {
        var point = _root.mapDesktopSVGPointer(editor, x, y);
        if (point[0]) {
            var focus = _root.focusDesktopSVG(editor);
            var hidden = _root.closeDesktopSVGId(editor);
            var ticket = desktopClipMenuTicket;
            var queued = _root.queueDesktopEditorJob(editor,
                ["clipContext", point[1], point[2], Math.max(2, 10 / point[3])], function(reply) {
                if (!editor.closed) {
                    var applied = _root.applyDesktopSVG(editor, reply);
                    if (!(desktopClipMenuTicket - ticket) * !!reply[5].length) {
                        var shown = _root.paintDesktopSVGClipMenu(editor, x, y);
                    }
                }
            });
        }
    }
};


// EN: Group the current selection, optionally opening the bound source draft.
// RU: Сгруппировать выделение и при необходимости открыть привязанный исходник.
groupDesktopClipSelection = function(editor, openCode, profile) {
    var queued = _root.queueDesktopEditorJob(editor, ["clipGroup"], function(reply) {
        if (!editor.closed) {
            var slot = reply[2];
            var applied = _root.applyDesktopSVG(editor, reply[3]);
            if (slot) {
                var selected = _root.selectDesktopLibraryClip(editor, slot);
                var drawn = _root.paintDesktopSVGScenePanel(editor);
                var shown = _root.presentDesktopEditor();
                if (openCode) {
                    var opened = _root.openDesktopClipSource(editor, slot, profile);
                }
            }
        }
    });
};


// EN: Route a secondary press or a complete click on an existing menu button.
// RU: Направить правое нажатие или завершённый клик по кнопке меню.
routeDesktopSVGClipMenu = function(kind, code, phase, x, y) {
    var mouse = !(kind - 2);
    var consumed = false;
    if (mouse * !(code - 4)) {
        if (!(phase - 2) * !desktopMenuOpen * !desktopFront.getInstanceAtDepth(7).item57) {
            var opened = _root.openDesktopSVGClipMenu(desktopPointerPane._desktopVector, x, y);
        }
        consumed = true;
    } else {
        var menu = desktopClipMenu;
        if (mouse * !(code - 1)) {
            if (!!menu * !(phase - 2)) {
                var command = menu.commands.getChildDepthAtPoint(x, y);
                if (command) {
                    menu.pressed = command;
                    consumed = true;
                } else {
                    var closed = _root.closeDesktopSVGClipMenu(true);
                }
            }
            if (!!menu * !!menu.pressed * !(phase - 3)) {
                var editor = menu.editor;
                var command = menu.commands.getChildDepthAtPoint(x, y);
                var pressed = menu.pressed;
                var closed = _root.closeDesktopSVGClipMenu(true);
                if (!(command - pressed) * !editor.closed) {
                    var profiles = [0, 1, 2, 3, 0];
                    var profile = profiles[command];
                    var grouped = _root.groupDesktopClipSelection(editor, !!profile, profile);
                }
                consumed = true;
            }
        }
        if (!!menu * !(kind - 3)) {
            var closed = _root.closeDesktopSVGClipMenu(true);
        }
    }
    if (consumed) {
        consumed = hostInput.accept();
    }
    return consumed;
};
