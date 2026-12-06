// Copyright (c) 2026 bhgv
// EN: Capture a window edge and commit its final rectangle in table pixels.
// RU: Захватывать границу окна и передавать итоговый прямоугольник в пикселях стола.


// EN: Apply an absolute extent to a floating draft or propose a document layout.
// RU: Применить размер плавающего черновика либо передать предложение компоновке.
applyDesktopWindowSize = function(pane, rect) {
    var draft = pane._desktopClipDraft;
    if (draft) {
        draft.x = rect[0];
        draft.y = rect[1];
        draft.width = rect[2];
        draft.height = rect[3];
        draft.maximized = false;
        var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
        var focused = _root.focusDesktopClipWindow(draft, true);
    } else {
        var note = pane._desktopNote;
        if (note) {
            note.x = rect[0];
            note.y = rect[1];
            note.width = rect[2];
            note.height = rect[3];
            note.maximized = false;
            var bound = _root.bindDesktopFloatingNote(note, desktopFrontWidth, desktopFrontHeight);
            var shown = _root.presentDesktopEditor(false, true);
        } else {
            var words = [];
            var at = 0;
            while (Math.max(0, rect.length - at)) {
                desktopWord = rect[at];
                var encoded = words.push(_root.encodeDesktopWord());
                at = at + 1;
            }
            var encoded = words.join("");
            var sent = desktopChromeCommands.push([6, pane._desktopWindowRoot, encoded]);
        }
    }
};


// EN: Find a draggable root behind the hit child and snapshot a border contact.
// RU: Найти корень окна за дочерним элементом и сохранить захват границы.
startDesktopWindowResize = function(x, y) {
    var pane = desktopPointerPane;
    if (!pane._desktopWindowRoot * !pane._desktopClipDraft * !pane._desktopNote) {
        pane = pane._parent;
    }
    var contact = false;
    if (!!pane._desktopWindowRoot + !!pane._desktopClipDraft + !!pane._desktopNote) {
        var point = _root.desktopCodeLocal(pane, x, y);
        var wide = pane._hitWidth;
        var high = pane._hitHeight;
        var left = !Math.max(0, point.x - 6);
        var right = !Math.max(0, wide - point.x - 6);
        var top = !Math.max(0, point.y - 6);
        var bottom = !Math.max(0, high - point.y - 6);
        if ((left + right + top + bottom) * !Math.max(0, 0 - point.x) *
            !Math.max(0, point.x - wide) * !Math.max(0, 0 - point.y) * !Math.max(0, point.y - high)) {
            var parent = pane._parent;
            var origin = _root.desktopCodeLocal(parent, x, y);
            contact = [pane, origin.x, origin.y, [left, top, right, bottom]];
            contact.original = [pane._x, pane._y, wide * pane._xscale / 100, high * pane._yscale / 100];
            contact.rect = contact.original;
            contact.depth = desktopFrontDepth;
            contact.key = pane._desktopWindowRoot;
            contact.draft = pane._desktopClipDraft;
            contact.note = pane._desktopNote;
            desktopLastTitleTap = false;
            desktopWindowResize = contact;
        }
    }
    return !!contact;
};


// EN: Bound the selected edges while keeping each opposite edge stationary.
// RU: Ограничить выбранные границы, сохраняя положение противоположных сторон.
sampleDesktopWindowResize = function(contact, x, y) {
    var pane = contact[0];
    var origin = contact.original;
    var sides = contact[3];
    var point = _root.desktopCodeLocal(pane._parent, x, y);
    var dx = Math.round(point.x - contact[1]);
    var dy = Math.round(point.y - contact[2]);
    var wide = Math.max(220, Math.min(2048, Math.round(origin[2] + dx * (sides[2] - sides[0]))));
    var high = Math.max(140, Math.min(2048, Math.round(origin[3] + dy * (sides[3] - sides[1]))));
    var left = Math.round(origin[0] + (origin[2] - wide) * sides[0]);
    var top = Math.round(origin[1] + (origin[3] - high) * sides[1]);
    if (!!pane._desktopClipDraft + !!pane._desktopNote) {
        wide = Math.min(wide, desktopFrontWidth - 8);
        high = Math.min(high, desktopFrontHeight - 8);
        left = Math.max(4, Math.min(left, desktopFrontWidth - wide - 4));
        top = Math.max(4, Math.min(top, desktopFrontHeight - high - 4));
    } else {
        left = Math.max(0 - 2048, Math.min(desktopFrontWidth - 128, left));
        top = Math.max(48, top);
    }
    contact.moved = Math.abs(dx * (sides[0] + sides[2])) + Math.abs(dy * (sides[1] + sides[3]));
    if (contact.moved) {
        contact.rect = [left, top, wide, high];
    } else {
        contact.rect = origin;
    }
};


// EN: Keep the mouse with the selected edge until release or cancellation.
// RU: Удерживать мышь за выбранной границей до отпускания или отмены.
routeDesktopWindowResize = function(kind, code, phase, x, y) {
    var contact = desktopWindowResize;
    var primary = !(kind - 2) * !(code - 1);
    var handled = false;
    if (contact) {
        if (!(kind - 8) * !(code - 6) + !(kind - 5)) {
            var canceled = _root.cancelDesktopWindowResize();
            handled = true;
        } else {
            if (primary) {
                var sampled = _root.sampleDesktopWindowResize(contact, x, y);
                if (!(phase - 3)) {
                    var canceled = _root.cancelDesktopWindowResize();
                    if (contact.moved) {
                        var applied = _root.applyDesktopWindowSize(contact[0], contact.rect);
                    }
                } else {
                    var scheduled = _root.scheduleDesktopResizeOutline(contact);
                }
                handled = true;
            }
        }
    } else {
        if (primary * !(phase - 2) * !desktopEditorInputHeld * !desktopMenuOpen *
            !desktopFront.getInstanceAtDepth(7).item57 * !desktopFront.getInstanceAtDepth(21) *
            !desktopInkPointer * !desktopSVGContact) {
            handled = _root.startDesktopWindowResize(x, y);
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};
