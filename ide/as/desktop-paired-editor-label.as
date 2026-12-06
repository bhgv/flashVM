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
            moved = Math.abs(previous[0] - view[5][4]) + Math.abs(previous[1] - view[6]) +
                Math.abs(previous[2] - body._width);
        }
        if (moved) {
            var caretX = body.getCaretX(view[5][2]);
            var left = Math.min(offset, body.maxhscroll);
            var right = left + Math.max(1, body._width - 4);
            if (Math.max(0, left - caretX)) {
                offset = Math.max(0, Math.floor(caretX));
            }
            if (Math.max(0, caretX + 1 - right)) {
                offset = Math.ceil(caretX - right + left + 1);
            }
        }
        var selection = body.setSelectionPreview(view[5][1], view[5][2], 13426431, 2315690);
    } else {
        var cleared = body.setSelectionPreview(0 - 1, 0 - 1, 13426431, 2315690);
    }
    editor.scrollCaret = [view[5][4], view[6], body._width];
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
