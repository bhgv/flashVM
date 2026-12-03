// Copyright (c) 2026 bhgv
// EN: Route focused frame edit input to the ordinary source worker.
// RU: Направлять ввод редактора кадра штатному потоку исходника.


// EN: Reserve workspace shortcuts while editing a draft. Ctrl+Enter applies
// and tests; Escape can cancel until the accepted commit is in flight.
// RU: Удерживать команды рабочего пространства при вводе черновика.
// Ctrl+Enter применяет и проверяет; Esc доступна до отправки принятой правки.
handleDesktopFrameEditorKey = function(editor, kind, code, phase, text, control) {
    var draft = editor.frameDraft;
    var command = !(kind - 1) * !!phase;
    if (command * !(code - 27) * !draft.committing) {
        var closed = _root.closeDesktopSVGFrameEditor(editor);
    } else {
        if (command * control * (!(code - 13) + !(code - 83))) {
            var applied = _root.applyDesktopSVGFrameEditor(editor, !(code - 13));
        } else {
            if (!draft.applying) {
                var typed = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return true;
};


// EN: Copy one caret hit in scalar units to the draft's private editor worker.
// RU: Передать позицию курсора в скалярах потоку редактора черновика.
placeDesktopFrameCaret = function(draft, x, y, extend) {
    var point = draft.pane.getTextScalarAtPoint(2, x, y);
    if (!!draft.frame * !draft.applying * (point + 1)) {
        var placed = _root.queueDesktopEditorJob(draft, ["point", draft.frame[5][0], point, extend], false);
    }
    return point + 1;
};


// EN: Route the primary pointer to the open source pane, retaining a captured
// release when it leaves that pane or a button dismisses it.
// RU: Направлять основной указатель панели кода, сохраняя захваченное
// отпускание за её пределами и после закрытия кнопкой.
routeDesktopFrameEditorPointer = function(kind, code, phase, x, y) {
    var primary = !(kind - 2) * !(code - 1);
    var capture = desktopFrameDraftPointer;
    var editor = desktopPointerPane._desktopVector;
    var draft = editor.frameDraft;
    var consumed = false;
    if (primary * !!capture * !!(phase - 2)) {
        if (!capture[0].closed * capture[1]) {
            var moved = _root.placeDesktopFrameCaret(capture[0], x, y, true);
        }
        if (!(phase - 3)) {
            desktopFrameDraftPointer = false;
        }
        consumed = true;
    } else {
        if (!!draft * (primary + !(kind - 3))) {
            consumed = true;
            if (primary * !(phase - 2)) {
                var focused = _root.focusDesktopSVG(editor);
                var button = draft.pane.buttons.getChildDepthAtPoint(x, y);
                desktopFrameDraftPointer = [draft, false];
                if (!!button * !(button - 3) * !draft.committing) {
                    var closed = _root.closeDesktopSVGFrameEditor(editor);
                } else {
                    if (!!button * (!(button - 1) + !(button - 2))) {
                        var applied = _root.applyDesktopSVGFrameEditor(editor, !(button - 2));
                    } else {
                        desktopFrameDraftPointer[1] = _root.placeDesktopFrameCaret(draft, x, y, desktopEditorShift);
                    }
                }
            }
            if (!(kind - 3) * !!draft.frame * !draft.applying) {
                var wheel = hostInput.get("wheel");
                var amount = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                var scroll = _root.queueDesktopEditorJob(draft, ["scroll", amount * (1 - 2 * !!Math.max(0, wheel))], false);
            }
        }
    }
    if (consumed) {
        if (primary * !(phase - 3) * !!desktopSVGRelease *
            !(desktopSVGRelease[0] - kind) * !(desktopSVGRelease[1] - code)) {
            desktopSVGRelease = false;
        }
        consumed = hostInput.accept();
    }
    return consumed;
};
