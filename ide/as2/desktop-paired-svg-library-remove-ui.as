// Copyright (c) 2026 bhgv
// EN: Show every confirmed MovieClip usage before an explicit deletion.
// RU: Показывать все использования MovieClip перед явным удалением.


// EN: Retire the borrowed overlay and redraw local controls.
// RU: Закрыть заимствованное окно и обновить локальные элементы.
closeDesktopLibraryRemoval = function() {
    var dialog = desktopLibraryRemoval;
    desktopLibraryRemoval = false;
    if (dialog.pane) {
        var removed = dialog.pane.removeMovieClip();
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Draw one page of checked owner, layer, frame and occurrence counts.
// RU: Нарисовать страницу проверенных областей, слоёв, кадров и количеств.
paintDesktopLibraryRemoval = function(dialog, width, height) {
    if (dialog.pane) {
        var removed = dialog.pane.removeMovieClip();
    }
    var layer = _root.desktopScenePaletteLayer();
    var pane = layer.createEmptyMovieClip("clipRemoval", Math.max(1, layer.getNextHighestDepth()));
    dialog.pane = pane;
    if (!dialog.width) {
        dialog.width = Math.min(500, width - 8);
        dialog.rows = Math.max(1, Math.min(7, Math.floor((height - 110) / 19)));
    }
    var rows = dialog.rows;
    var wide = dialog.width;
    var tall = 90 + rows * 19;
    pane._x = Math.max(4, Math.round((width - wide) / 2));
    pane._y = Math.max(4, Math.round((height - tall) / 2));
    pane._hitWidth = wide;
    pane._hitHeight = tall;
    dialog.rows = rows;
    var skin = _root.drawDesktopChromeItem(pane, 1, 1, [0, 0, wide, tall], 4, "", true);
    var background = _root.paintDesktopSVGRect(pane, 4, 25, wide - 8, tall - 29, 15922423);
    var title = pane.createTextField("title", 2, 10, 4, wide - 20, 19);
    var format = title.getNewTextFormat();
    format.color = 16185078;
    format.size = 11;
    var styled = title.setNewTextFormat(format);
    title.text = "Delete MovieClip · " + dialog.plan[0];
    var refs = dialog.plan[3];
    var first = Math.max(0, Math.min(Math.max(0, refs.length - 1), dialog.first));
    dialog.first = first;
    var list = pane.createTextField("list", 3, 10, 28, wide - 20, rows * 19 + 10);
    list.multiline = true;
    var header = "Placed references";
    if (!refs.length) {
        header = "No placed references";
    }
    var lines = [header];
    var at = first;
    while (Math.max(0, Math.min(refs.length, first + rows) - at)) {
        var use = refs[at];
        var line = use[0];
        if (use[2]) {
            line = line + " / " + use[1] + " / frame " + use[2];
        }
        var added = lines.push(line + "  (" + use[3] + ")");
        at = at + 1;
    }
    list.text = lines.join("\n");
    var hint = pane.createTextField("hint", 4, 10, tall - 47, wide - 20, 20);
    hint.text = dialog.message;
    if (!dialog.message * !!refs.length) {
        hint.text = (first + 1) + "–" + at + " of " + refs.length + " · Undo restores the deletion.";
    }
    if (dialog.plan[4]) {
        hint.text = "Leave this MovieClip's edit path before deleting it.";
    }
    var buttons = pane.createEmptyMovieClip("buttons", 5);
    if (dialog.plan[4]) {
        var row = _root.paintDesktopSVGSceneRow(buttons, tall - 23, wide, [1, 2, 4], ["Previous", "Next", "Cancel"]);
    } else {
        var confirm = "Delete";
        if (refs.length) {
            confirm = "Remove All & Delete";
        }
        var row = _root.paintDesktopSVGSceneRow(buttons, tall - 23, wide, [1, 2, 3, 4],
            ["Previous", "Next", confirm, "Cancel"]);
    }
    var shown = _root.presentDesktopEditor();
};


// EN: Request current usages and keep the previous state alive until the reply.
// RU: Запросить актуальные ссылки и удержать состояние до ответа потока.
inspectDesktopLibraryRemoval = function(editor, slot, serial, message) {
    var queued = _root.queueDesktopEditorJob(editor, ["clipDeletePlan", slot], function(reply) {
        var plan = reply[2];
        if (!editor.closed * !!plan * !(serial - plan[2])) {
            var closed = _root.closeDesktopLibraryRemoval();
            var dialog = [];
            dialog.editor = editor;
            dialog.slot = slot;
            dialog.serial = serial;
            dialog.plan = plan;
            dialog.first = 0;
            dialog.message = message;
            desktopLibraryRemoval = dialog;
            var shown = _root.paintDesktopLibraryRemoval(dialog, desktopFrontWidth, desktopFrontHeight);
        }
    });
};


// EN: Close every attached profile before inspecting a definition's references.
// RU: Закрыть все связанные исходники перед проверкой ссылок определения.
requestDesktopLibraryRemoval = function(editor, slot, serial, profile) {
    if (!profile) {
        profile = 1;
    }
    var draft = false;
    while (profile <= 3 && !draft) {
        var key = _root.desktopClipDraftKey(slot, profile);
        draft = editor.clipDrafts[key];
        profile = profile + 1;
    }
    if (draft) {
        var waiting = _root.requestDesktopClipClose(draft, function() {
            var more = _root.requestDesktopLibraryRemoval(editor, slot, serial, profile);
        }, false);
    } else {
        var checked = _root.inspectDesktopLibraryRemoval(editor, slot, serial, "");
    }
};


// EN: Apply a reviewed deletion or refresh the reference list on a stale reply.
// RU: Выполнить проверенное удаление либо обновить список при устаревшем ответе.
confirmDesktopLibraryRemoval = function(dialog) {
    var editor = dialog.editor;
    dialog.pending = true;
    var queued = _root.queueDesktopEditorJob(editor,
        ["clipDelete", dialog.slot, dialog.plan[1], dialog.serial], function(reply) {
            if (!editor.closed) {
                var applied = _root.applyDesktopSVG(editor, reply);
                var message = reply[9][5];
                var closed = _root.closeDesktopLibraryRemoval();
                if (message) {
                    var checked = _root.inspectDesktopLibraryRemoval(editor, dialog.slot, dialog.serial, message);
                }
            }
        });
};
