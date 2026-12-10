// Copyright (c) 2026 bhgv
// EN: Retain the diagnostic overlay with its visible source pane.
// RU: Удерживать слой диагностики вместе с видимым окном исходника.


// EN: Show an unlocated notice in the source viewport of editor.
// RU: Показать сообщение без позиции в области исходника редактора editor.
paintDesktopSourceNotice = function(editor, message) {
    var pane = editor.pane;
    var clip = pane.createEmptyMovieClip("sourceNotice", 31);
    var measured = _root.prepareDesktopDiagnosticBubble(pane, clip, message, false);
    editor.diagnosticCaret = _root.desktopDiagnosticCaret(editor, pane.body);
    var placed = _root.updateDesktopEditorDiagnostics(editor);
};


// EN: Reposition the previous range on scroll; with no visible range, retire the overlay.
// RU: Переместить отметку при прокрутке и убрать её, когда диапазон вышел из вида.
paintDesktopDiagnosticOverlay = function(editor, range, mark) {
    var pane = editor.pane;
    var overlay = pane.compileError;
    if (range) {
        var body = pane.body;
        var viewport = [body._x, body._y, body._width, body._height, body.hscroll].join("/");
        var geometry = mark[5] + "/" + viewport + "/" + range.join("/") + "/" + body.text;
        if (!overlay || overlay._desktopGeometry != geometry) {
            overlay = pane.createEmptyMovieClip("compileError", 30);
            overlay._desktopGeometry = geometry;
            var anchors = _root.paintDesktopDiagnosticSpan(body, overlay, range);
            if (anchors && editor.dismissedCompileSerial != mark[5]) {
                var measured = _root.prepareDesktopDiagnosticBubble(pane, overlay, mark[4], anchors);
            }
        }
    }
    if (!range && overlay) {
        var removed = overlay.removeMovieClip();
    }
    if ((pane.compileError && pane.compileError.balloon) || pane.sourceNotice) {
        editor.diagnosticCaret = _root.desktopDiagnosticCaret(editor, pane.body);
        var placed = _root.updateDesktopEditorDiagnostics(editor);
    }
};


// EN: Lay out retained balloons around editor's caret and the last mouse hit.
// Return whether this editor's raster is dirty.
// RU: Разместить сохранённые балуны вокруг каретки и последней точки мыши.
// Вернуть признак изменения изображения редактора.
updateDesktopEditorDiagnostics = function(editor) {
    var changed = false;
    if (editor && !editor.closed && editor.pane && editor.pane.body) {
        var pane = editor.pane;
        var overlay = pane.compileError;
        var notice = pane.sourceNotice;
        var mark = pane._desktopCompileMark;
        var located = overlay && overlay.balloon && mark && editor.dismissedCompileSerial != mark[5];
        if (located || notice) {
            var mouse = false;
            if (desktopDiagnosticMouse) {
                mouse = _root.desktopCodeLocal(pane, desktopDiagnosticMouse[0], desktopDiagnosticMouse[1]);
            }
            if (located) {
                changed = _root.layoutDesktopDiagnosticBalloon(pane, overlay, editor.diagnosticCaret, mouse);
            }
            if (notice) {
                var shown = _root.layoutDesktopDiagnosticBalloon(pane, notice, editor.diagnosticCaret, mouse);
                changed = changed || shown;
            }
        }
    }
    return changed;
};


// EN: Reposition the entered and departed panes for a new stage-space mouse hit.
// RU: Переместить балуны в новом и покинутом окнах по точке мыши на сцене.
hoverDesktopEditorDiagnostic = function(editor, x, y) {
    desktopDiagnosticMouse = [x, y];
    var previous = desktopDiagnosticHover;
    desktopDiagnosticHover = editor;
    if (previous && previous != editor && _root.updateDesktopEditorDiagnostics(previous)) {
        var departed = _root.presentDesktopEditor(previous.pane);
    }
    if (_root.updateDesktopEditorDiagnostics(editor)) {
        var shown = _root.presentDesktopEditor(editor.pane);
    }
};


// EN: Dismiss this mark's balloon until a fresh serial arrives. Preserve the
// source highlight and return whether the action hid a message.
// RU: Скрыть балун этой отметки до получения нового номера. Сохранить
// выделение исходника и вернуть, было ли скрыто сообщение.
dismissDesktopEditorDiagnostic = function(editor) {
    var pane = editor.pane;
    var mark = pane._desktopCompileMark;
    var changed = false;
    if (mark && editor.dismissedCompileSerial != mark[5]) {
        editor.dismissedCompileSerial = mark[5];
        if (pane.compileError && pane.compileError.balloon) {
            changed = _root.placeDesktopDiagnosticBalloon(pane.compileError, false);
        }
    }
    if (pane.sourceNotice) {
        var removed = pane.sourceNotice.removeMovieClip();
        changed = true;
    }
    if (changed) {
        var shown = _root.presentDesktopEditor(pane);
    }
    return changed;
};


// EN: Reopen the dismissed balloon for the current text before forwarding F8.
// RU: Вернуть закрытый балун для текущего текста перед передачей F8.
reopenDesktopEditorDiagnostic = function(editor) {
    var pane = editor.pane;
    var mark = pane._desktopCompileMark;
    if (mark && editor.dismissedCompileSerial == mark[5] && editor.frame &&
        editor.frame[6] == editor.synced && !editor.pending && !editor.queue.length) {
        editor.dismissedCompileSerial = false;
        if (pane.compileError) {
            pane.compileError._desktopGeometry = false;
        }
        var painted = _root.paintDesktopCompilerMark(editor);
        var presented = _root.presentDesktopEditor(pane);
    }
};
