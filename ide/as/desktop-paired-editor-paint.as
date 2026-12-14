// Copyright (c) 2026 bhgv
// EN: Apply immutable editor views to owner-local TextFields.
// RU: Применять неизменяемые виды редактора к локальным TextField владельца.


// EN: Show the file/view failure inline while preserving the local buffer.
// RU: Показать ошибку файла или вида в окне с сохранением локального буфера.
desktopEditorError = function(editor, message) {
    if (!editor.closed && editor.pane) {
        var shown = _root.paintDesktopSourceNotice(editor, message);
        var painted = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Update the text and syntax runs, using old when this body already shows it.
// RU: Обновить текст и подсветку, используя old, когда он уже показан в body.
paintDesktopEditorText = function(body, view, old) {
    var prior = "";
    if (old) {
        prior = old[2];
    } else {
        prior = body.text;
    }
    var changed = prior != view[2];
    var language = body._desktopEditorLanguage;
    var state = body._desktopEditorState;
    if (changed || language != view.language || state != view[4]) {
        var splice = view.editDelta;
        if (old && splice && state == view[4] && language == view.language && body.text == prior) {
            var inserted = ProgramEditor.show(body, splice[1], view.language, view[4], splice[0], splice[2]);
        } else {
            var painted = ProgramEditor.show(body, view[2], view.language, view[4]);
        }
        body._desktopEditorLanguage = view.language;
        body._desktopEditorState = view[4];
    }
    return changed;
};


// EN: Derive the number of logical rows that fit the current clip's body.
// RU: Вычислить число логических строк, помещающихся в тело текущего клипа.
resizeDesktopEditor = function(editor) {
    var pane = editor.pane;
    var space = _root.reserveDesktopSourceScrollbars(pane);
    var attached = _root.layoutDesktopAttachedEdit(editor);
    var rows = Math.max(1, Math.min(128, pane.body.getViewLineCapacity()));
    if (!!pane.body * (rows - editor.rows)) {
        editor.rows = rows;
        var frame = editor.frame;
        var keepCaret = !!editor.focused * !!frame * (frame[5][2] + 1);
        var queued = _root.queueDesktopEditorJob(editor, ["rows", rows, keepCaret], false);
    }
};


// EN: Copy one accepted viewport to the existing body and line-number fields.
// RU: Скопировать принятый вид в существующие поля исходника и номеров строк.
paintDesktopEditor = function(editor) {
    var pane = editor.pane;
    var view = editor.frame;
    var tip = desktopDebugTip;
    if (view && tip && tip.pane._dragRasterKey == pane._dragRasterKey &&
        (tip.base != view[5][0] || tip.revision != view[6])) {
        var cleared = _root.clearDesktopDebugTip();
    }
    if (!editor.closed && pane.body && view) {
        var body = pane.body;
        var space = _root.reserveDesktopSourceScrollbars(pane);
        var attached = _root.layoutDesktopAttachedEdit(editor);
        var margin = _root.layoutDesktopCodeShelf(editor, pane, body);
        var gutter = pane.lineNumbers;
        if (!gutter) {
            gutter = pane.createTextField("lineNumbers", 3, 5, body._y, 32, body._height);
            var style = gutter.getNewTextFormat();
            style.size = 11;
            style.color = 6579326;
            style.align = "right";
            var formatted = gutter.setNewTextFormat(style);
            gutter.multiline = true;
            gutter.wordWrap = false;
        }
        if (gutter._height != body._height) {
            gutter._height = body._height;
        }
        if (gutter._x - margin - 5) {
            gutter._x = margin + 5;
        }
        if (Math.abs(gutter.text.length - view[3].length) + !!gutter.text.indexOf(view[3])) {
            gutter.text = view[3];
        }
        var points = _root.paintDesktopBreakpoints(editor);
        var text = _root.paintDesktopEditorText(body, view);
        var labels = _root.paintDesktopEditorLabel(editor, pane, body, view);
        var diagnostic = _root.paintDesktopCompilerMark(editor);
        var bars = _root.paintDesktopSourceScrollbars(editor);
        var footer = _root.paintDesktopAttachedEdit(editor);
        editor.paintedPane = pane;
    }
};


// EN: Reuse the pane layout for cursor moves and edits within the same visible lines.
// RU: Переиспользовать разметку при движении каретки и правках в тех же видимых строках.
updateDesktopEditorViewport = function(editor, old, view) {
    var pane = editor.pane;
    var body = pane.body;
    var updated = old && body && editor.paintedPane == pane && !desktopDebugWorkspaceJump &&
        !editor.attachedEdit && !pane._desktopCompileMark && !desktopDebugTip && !old[9] && !view[9] &&
        old[7] == view[7] && old[5][0] == view[5][0] &&
        old[5][6] == view[5][6] && old[5][7] == view[5][7] && old[3] == view[3];
    if (updated) {
        var horizontal = body.hscroll;
        var changed = _root.paintDesktopEditorText(body, view, old);
        var labels = _root.paintDesktopEditorLabel(editor, pane, body, view);
        if (changed || body.hscroll != horizontal) {
            var bars = _root.paintDesktopSourceScrollbars(editor);
        }
    }
    return updated;
};


// EN: Schedule a changed pane, advancing hit geometry when a window appears, moves or closes.
// RU: Передать изменившуюся панель и обновить геометрию ввода при появлении, переносе или закрытии окна.
presentDesktopEditor = function(pane, geometryChanged) {
    if (desktopInputEnabled) {
        if (geometryChanged) {
            var debug = _root.refreshDesktopDebugMirrors();
        }
        var marker = _root.paintDesktopFocusMarker();
        desktopPresentation = desktopPresentation + 1;
        if (!!pane * !pane._dragRasterKey * pane._parent._desktopWindowRoot) {
            pane = pane._parent;
        }
        var key = pane._dragRasterKey;
        if (key * !desktopScenePalettesDirty * !geometryChanged) {
            var changed = hostInput.publishFrame(desktopPresentation, true, key, pane);
        } else {
            desktopScenePalettesDirty = false;
            var shown = hostInput.publishFrame(desktopPresentation, !geometryChanged);
        }
    }
};


// EN: Handle one ordered private worker publication and repaint its live pane.
// RU: Принять очередной ответ частного потока и перерисовать его живую панель.
applyDesktopEditorReply = function(editor, reply, clipboardTicket) {
    if (!editor.closed) {
        if (!reply[1].indexOf("copy")) {
            var copied = _root.publishDesktopClipboard(reply[2], clipboardTicket);
            if (reply[2]) {
                editor.lastClipboardCopy = reply[2];
                editor.clipboardRevision = desktopClipboardRevision;
                var repaint = _root.queueDesktopEditorJob(editor, ["rows", editor.rows], false);
            }
        } else {
            if (!reply[1].indexOf("notice")) {
                var note = _root.desktopEditorError(editor, reply[2]);
                reply = reply[3];
            }
            var old = editor.frame;
            if (editor.codePopup && (old[6] != reply[6] || old[5][4] != reply[5][4] ||
                old[5][0] != reply[5][0])) {
                var closed = _root.closeDesktopCodeCompletion(editor, false);
            }
            editor.frame = reply;
            var reused = _root.updateDesktopEditorViewport(editor, old, reply);
            if (!reused) {
                var attached = _root.beginDesktopAttachedEdit(editor);
                var updated = _root.paintDesktopEditor(editor);
            }
            if (!reused || old[6] != reply[6]) {
                var analysis = _root.scheduleDesktopEditorAnalysis(editor);
            }
            var shown = _root.presentDesktopEditor(editor.pane);
            var watched = _root.followDesktopDebugCaret(editor);
        }
    }
};
