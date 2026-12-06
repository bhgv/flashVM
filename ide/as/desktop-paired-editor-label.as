// Copyright (c) 2026 bhgv
// EN: Update the caret and title of one live editor pane.
// RU: Обновлять курсор и заголовок живого окна редактора.


// EN: Keep the selection and dirty marker on the display owner.
// RU: Хранить выделение и индикатор правок у владельца изображения.
paintDesktopEditorLabel = function(editor, pane, body, view) {
    var previous = editor.scrollCaret;
    var offset = editor.horizontal;
    if (!offset) {
        offset = 0;
    }
    if (editor.focused * (view[5][2] + 1)) {
        var moved = !previous;
        if (previous) {
            moved = Math.abs(previous[0] - view[5][4]) + Math.abs(previous[1] - view[6]);
        }
        if (moved) {
            var caretX = Math.floor(view[5][3] * 67 / 10);
            offset = Math.max(0, caretX - body._width + 13, Math.min(offset, caretX));
        }
        var selection = body.setSelectionPreview(view[5][1], view[5][2], 13426431, 2315690);
    } else {
        var cleared = body.setSelectionPreview(0 - 1, 0 - 1, 13426431, 2315690);
    }
    editor.scrollCaret = [view[5][4], view[6]];
    editor.horizontal = offset;
    var visible = Math.min(offset, body.maxhscroll);
    if (body.hscroll - visible) {
        body.hscroll = visible;
    }
    pane._desktopCaret = view[5][2];
    pane._desktopAnchor = view[5][1];
    var title = pane._desktopSourceTitle;
    if (!title) {
        title = pane.caption.text;
        if (!title.indexOf("* ")) {
            title = title.substr(2);
        }
        pane._desktopSourceTitle = title;
    }
    if ((view[6] - editor.synced) + (editor.base - editor.saved)) {
        title = "* " + title;
    }
    if (Math.abs(pane.caption.text.length - title.length) + !!pane.caption.text.indexOf(title)) {
        pane.caption.text = title;
    }
};
