// Copyright (c) 2026 bhgv
// EN: Route floating MovieClip code window gestures to the normal source worker.
// RU: Направлять жесты окна кода MovieClip штатному потоку исходника.


// EN: Start a title drag, a source selection or one command for this window.
// RU: Начать перенос за заголовок, выделение кода или команду этого окна.
pressDesktopClipWindow = function(draft, x, y) {
    var focused = _root.focusDesktopClipWindow(draft);
    var pane = draft.pane;
    var button = pane.buttons.getChildDepthAtPoint(x, y);
    var drag = !button * !Math.max(0, y - pane._y - 24);
    var captured = [draft, drag, x - pane._x, y - pane._y];
    if (button) {
        var handled = _root.pressDesktopClipButton(draft, button);
    } else {
        if (!drag * !!draft.frame * !draft.closeRequest) {
            captured[4] = _root.placeDesktopFrameCaret(draft, x, y, desktopEditorShift);
        }
    }
    desktopClipPointer = captured;
};


// EN: Route a copied button hit to editing or to the pending close decision.
// RU: Направить нажатие в редактор или к текущему решению о закрытии.
pressDesktopClipButton = function(draft, button) {
    if (draft.confirmClose) {
        var choice = button;
        if (!(button - 4)) {
            choice = 8;
        }
        var resolved = _root.chooseDesktopClipClose(draft, choice);
    } else {
        if (Math.max(0, button - 2)) {
            var closed = _root.requestDesktopClipClose(draft, false, false);
        } else {
            var applied = _root.applyDesktopClipSource(draft, !(button - 2));
        }
    }
};


// EN: Keep the captured release local and process copied coordinates in the same pane.
// RU: Удержать отпускание и обрабатывать скопированные координаты в той же панели.
routeDesktopClipWindowPointer = function(kind, code, phase, x, y) {
    var primary = !(kind - 2) * !(code - 1);
    var down = primary * !(phase - 2);
    var held = desktopClipPointer;
    var draft = desktopPointerPane._desktopClipDraft;
    var consumed = false;
    if (!!held * (primary + !(kind - 8) * !(code - 6))) {
        if (!held[0].closed * primary * !(phase - 1)) {
            if (held[1]) {
                var moved = _root.moveDesktopClipWindow(held[0], x - held[2], y - held[3],
                    desktopFrontWidth, desktopFrontHeight);
                var shown = _root.presentDesktopEditor();
            } else {
                if (held[4]) {
                    var selected = _root.placeDesktopFrameCaret(held[0], x, y, true);
                }
            }
        }
        if (!(phase - 3)) {
            desktopClipPointer = false;
        }
        consumed = true;
    } else {
        if (draft) {
            if (down) {
                var pressed = _root.pressDesktopClipWindow(draft, x, y);
            }
            if (!(kind - 3) * !hostInput.get("control") * !!draft.frame) {
                var wheel = hostInput.get("wheel");
                var count = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                var scrolled = _root.queueDesktopEditorJob(draft, ["scroll", count * (1 - 2 * !!Math.max(0, wheel))], false);
            }
            consumed = true;
        } else {
            if (desktopClipFocus.closeRequest) {
                consumed = true;
            } else {
                if (down * !!desktopClipFocus) {
                    var blurred = _root.focusDesktopClipWindow(false);
                }
            }
        }
    }
    if (consumed) {
        consumed = hostInput.accept();
    }
    return consumed;
};


// EN: Route code keys to the focused source, including its local Apply action.
// RU: Направить клавиши в активный исходник, включая локальное применение кода.
handleDesktopClipWindowKey = function(draft, kind, code, phase, text, control) {
    var command = !(kind - 1) * !!phase;
    if (draft.closeRequest) {
        if (command * !(code - 27)) {
            var kept = _root.chooseDesktopClipClose(draft, 8);
        }
        if (command * !(code - 13)) {
            var applied = _root.chooseDesktopClipClose(draft, 6);
        }
    } else {
        if (command * (!(code - 27) + control * !(code - 87))) {
            var closed = _root.requestDesktopClipClose(draft, false, false);
        } else {
            if (command * control * (!(code - 13) + !(code - 83))) {
                var saved = _root.applyDesktopClipSource(draft, !(code - 13));
            } else {
                var typed = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return true;
};
