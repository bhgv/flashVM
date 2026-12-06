// Copyright (c) 2026 bhgv
// EN: Pan the captured editor content with a middle button or two contacts.
// RU: Прокручивать захваченное содержимое средней кнопкой или двумя пальцами.


// EN: Capture the visible content and its original offsets in pane-local pixels.
// RU: Захватить видимое содержимое и исходные смещения в пикселях панели.
beginDesktopContentPan = function(kind, code, x, y) {
    var pane = desktopPointerPane;
    var editor = _root.desktopCodePointerEditor();
    var drawing = pane._desktopVector;
    var contact = false;
    if (!!editor.frame * !editor.closed) {
        var body = editor.pane.body;
        var start = _root.desktopCodeLocal(editor.pane, x, y);
        var u = start.x - body._x;
        var v = start.y - body._y;
        if (!(Math.max(0, 0 - u) + Math.max(0, u - body._width) +
            Math.max(0, 0 - v) + Math.max(0, v - body._height))) {
            contact = [editor, kind, code, start.x, start.y, body.hscroll, editor.frame[7]];
            contact.line = Math.max(1, body._height / Math.max(1, editor.rows));
            contact.last = contact[6];
        }
    }
    if (!contact * !!drawing.frame * !drawing.sceneTesting) {
        var mapped = _root.mapDesktopSVGPointer(drawing, x, y);
        if (mapped[0]) {
            var start = _root.desktopCodeLocal(drawing.pane, x, y);
            var camera = drawing.frame[4];
            contact = [drawing, kind, code, start.x, start.y, camera[1], camera[2], mapped[3]];
            contact.vector = true;
            contact.last = camera[1];
            contact.lastY = camera[2];
        }
    }
    desktopContentPan = contact;
    return !!contact;
};


// EN: Coalesce adjacent absolute scroll positions without crossing a document edit.
// RU: Объединять соседние позиции прокрутки до границы правки документа.
queueDesktopContentPosition = function(editor, job) {
    var last = editor.queue[editor.queue.length - 1];
    if (!!last * !last[1] * !last[0][0].indexOf(job[0])) {
        last[0] = job;
    } else {
        var queued = _root.queueDesktopEditorJob(editor, job, false);
    }
};


// EN: Translate from the original point on each sample, leaving selection and window position intact.
// RU: Вычислять сдвиг от исходной точки, сохраняя выделение и положение окна.
sampleDesktopContentPan = function(contact, x, y) {
    var editor = contact[0];
    var point = _root.desktopCodeLocal(editor.pane, x, y);
    var dx = contact[3] - point.x;
    var dy = contact[4] - point.y;
    if (contact.vector) {
        var left = Math.round(contact[5] + dx / contact[7]);
        var top = Math.round(contact[6] + dy / contact[7]);
        if (Math.abs(left - contact.last) + Math.abs(top - contact.lastY)) {
            contact.last = left;
            contact.lastY = top;
            var moved = _root.queueDesktopContentPosition(editor, ["panCamera", left, top]);
        }
    } else {
        var moved = _root.scrollDesktopSourceHorizontal(editor, contact[5] + dx);
        var top = Math.round(contact[6] + dy / contact.line);
        if (top - contact.last) {
            contact.last = top;
            var queued = _root.queueDesktopContentPosition(editor, ["scrollTo", top]);
        }
    }
};


// EN: Keep an admitted gesture with its original pane until release or cancellation.
// RU: Удерживать принятый жест за исходной панелью до отпускания или отмены.
routeDesktopContentPan = function(kind, code, phase, x, y) {
    var mouse = !(kind - 2) * !(code - 2);
    var touch = !(kind - 8) * !(code - 2);
    var contact = desktopContentPan;
    var handled = false;
    if (contact) {
        if (contact[0].closed + !(kind - 8) * !(code - 6) + !(kind - 5)) {
            desktopContentPan = false;
        } else {
            if (!(kind - contact[1]) * !(code - contact[2])) {
                var moved = _root.sampleDesktopContentPan(contact, x, y);
                if (!(phase - 3)) {
                    desktopContentPan = false;
                }
                handled = true;
            }
        }
    } else {
        var down = mouse * !(phase - 2) + touch * !(phase - 1);
        if (down * !desktopEditorInputHeld * !desktopMenuOpen * !desktopFront.getInstanceAtDepth(7).item57 *
            !desktopFront.getInstanceAtDepth(21) * !desktopClipMenu * !desktopLibraryRemoval) {
            handled = _root.beginDesktopContentPan(kind, code, x, y);
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};
