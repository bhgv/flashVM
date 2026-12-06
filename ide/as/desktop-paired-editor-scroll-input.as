// Copyright (c) 2026 bhgv
// EN: Route track presses, captured thumbs and wheel input to the source viewport.
// RU: Направлять нажатия на дорожки, захват бегунков и колесо в вид исходника.


// EN: Apply a copied scrollbar sample. The editor worker owns the logical row.
// RU: Применить отсчёт полосы. Логическая строка принадлежит потоку редактора.
moveDesktopSourceThumb = function(contact, point) {
    var editor = contact[0];
    var body = editor.pane.body;
    var axis = contact[1];
    var position = point.x - body._x;
    var bar = editor.sourceHorizontal;
    if (axis) {
        position = point.y - body._y;
        bar = editor.sourceVertical;
    }
    var fraction = _root.desktopScrollbarFraction(position, contact[2], bar[0]);
    var target = Math.round(fraction * bar[1]);
    if (axis) {
        if (target - contact[3]) {
            contact[3] = target;
            var moved = _root.queueDesktopEditorJob(editor, ["scrollTo", target + 1], false);
        }
    } else {
        var moved = _root.scrollDesktopSourceHorizontal(editor, target);
    }
};


// EN: Keep a thumb drag with its original editor even over another window.
// RU: Сохранять бегунок за исходным редактором даже над другим окном.
routeDesktopSourceScroll = function(kind, code, phase, x, y) {
    var contact = desktopSourceScroll;
    var primary = !(kind - 2) * !(code - 1);
    var handled = false;
    if (contact) {
        var editor = contact[0];
        if (editor.closed + !editor.pane.sourceScrollbars + !(kind - 8) * !(code - 6)) {
            desktopSourceScroll = false;
        } else {
            if (primary) {
                var point = _root.desktopCodeLocal(editor.pane, x, y);
                var moved = _root.moveDesktopSourceThumb(contact, point);
                if (!(phase - 3)) {
                    desktopSourceScroll = false;
                }
                handled = true;
            }
        }
    } else {
        var editor = _root.desktopCodePointerEditor();
        if (!!editor.pane.sourceScrollbars * !editor.closed) {
            handled = _root.startDesktopSourceScroll(editor, kind, primary * !(phase - 2), x, y);
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};


// EN: Admit a wheel over text or a primary press within a scrollbar track.
// RU: Принять колесо над текстом или нажатие внутри дорожки прокрутки.
startDesktopSourceScroll = function(editor, kind, down, x, y) {
    var point = _root.desktopCodeLocal(editor.pane, x, y);
    var body = editor.pane.body;
    var dx = point.x - body._x;
    var dy = point.y - body._y;
    var withinX = !Math.max(0, 0 - dx) * Math.max(0, body._width - dx);
    var withinY = !Math.max(0, 0 - dy) * Math.max(0, body._height - dy);
    var vertical = !!withinY * !Math.max(0, body._width - dx) * Math.max(0, body._width + 10 - dx);
    var horizontal = !!withinX * !Math.max(0, body._height - dy) * Math.max(0, body._height + 10 - dy);
    var handled = false;
    if (down * (vertical + horizontal)) {
        var bar = editor.sourceHorizontal[0];
        var position = dx;
        if (vertical) {
            bar = editor.sourceVertical[0];
            position = dy;
        }
        var focused = _root.focusDesktopCodePane(editor);
        var grab = _root.desktopScrollbarGrab(position, bar);
        desktopSourceScroll = [editor, !!vertical, grab, 0 - 1];
        var moved = _root.moveDesktopSourceThumb(desktopSourceScroll, point);
        handled = true;
    }
    if (!(kind - 3) * !hostInput.get("control") * (withinX * withinY + vertical + horizontal)) {
        var wheel = hostInput.get("wheel");
        var amount = Math.max(1, Math.min(24, Math.round(Math.abs(wheel)))) * (1 - 2 * !!Math.max(0, wheel));
        if (desktopEditorShift + horizontal) {
            var moved = _root.scrollDesktopSourceHorizontal(editor, editor.pane.body.hscroll + 24 * amount);
        } else {
            var moved = _root.queueDesktopEditorJob(editor, ["scroll", amount], false);
        }
        handled = true;
    }
    return handled;
};
