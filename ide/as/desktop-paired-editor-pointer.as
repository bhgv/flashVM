// Copyright (c) 2026 bhgv
// EN: Resolve editor pointer hits against the owner-local shaped TextField.
// RU: Проверять попадания указателя по готовой раскладке TextField владельца.


// EN: Consume a source click, selection drag or wheel without an edit message.
// RU: Принять клик, выделение или колесо без сообщения о правке в DisVM.
routeDesktopEditorPointer = function(phase, code, x, y) {
    var consumed = false;
    var editor = desktopPointerPane._desktopEditor;
    var point = 0 - 1;
    if (!!desktopEditorPointer * !(code - 1) * (phase - 1)) {
        editor = desktopEditorPointer;
    }
    if (!!editor.frame * !editor.closed) {
        point = editor.pane.getTextScalarAtPoint(2, x, y);
        if (!(code - 4) + !(code - 5)) {
            var lines = Math.max(1, Math.min(24, Math.round(Math.abs(hostInput.get("wheel")))));
            var moved = _root.queueDesktopEditorJob(editor, ["scroll", lines * (2 * !(code - 5) - 1)], false);
            consumed = true;
        }
        if (!(code - 1) * (point + 1)) {
            var begin = !(phase - 1);
            if (begin) {
                desktopEditorPointer = editor;
                var focused = _root.focusDesktopSource(editor);
            }
            if (desktopEditorPointer) {
                var placed = _root.queueDesktopEditorJob(editor,
                    ["point", editor.frame[5][0], point, !begin + begin * desktopEditorShift], false);
                consumed = true;
            }
        }
    }
    if (!(phase - 3) * !!desktopEditorPointer) {
        desktopEditorPointer = false;
        consumed = true;
    }
    if (consumed) {
        var accepted = hostInput.accept();
    }
    return consumed;
};


// EN/RU: Accept editor input from the native offer / Принять ввод редактора из нативного события.
routeDesktopOfferedPointer = function(kind, code, phase) {
    if ((kind == 2 && code == 1 && phase == 2) || (kind == 8 && code == 2 && phase == 1)) {
        var blurred = _root.focusDesktopAttachedMovieKeys(false);
    }
    if (!(kind - 2) * !!code * !(phase - 2) * !!desktopSVGPropertyOwner.objectIdEdit.inline) {
        var blurred = _root.blurDesktopSVGMeasure(desktopSVGPropertyOwner, code, desktopPointerX, desktopPointerY);
    }
    var handled = _root.routeDesktopFilePointer(kind, code, phase, desktopPointerX, desktopPointerY);
    if (!handled) {
        handled = _root.routeDesktopContentPan(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopWindowResize(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopFloatingNote(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopWatch(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopCodeToolsPointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled * !desktopEditorInputHeld) {
        handled = _root.routeDesktopSourceScroll(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopSVGPropertyPointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopSVGStylePointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopLibraryRemoval(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopSVGClipMenu(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopClipWindowPointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopTutorialPointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopScenePalettePointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled * !desktopEditorInputHeld) {
        handled = _root.routeDesktopShellScroll(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled * !desktopEditorInputHeld * !desktopFront.getInstanceAtDepth(7).item57) {
        handled = _root.routeDesktopSVGRulerPointer(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        handled = _root.routeDesktopChrome(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled * !desktopEditorInputHeld * !desktopFront.getInstanceAtDepth(7).item57) {
        handled = _root.routeDesktopSVGScroll(kind, code, phase, desktopPointerX, desktopPointerY);
    }
    if (!handled * !desktopEditorInputHeld * !desktopFront.getInstanceAtDepth(7).item57) {
        handled = _root.routeDesktopSVGInput(kind, code, phase);
    }
    if (!handled * !desktopEditorInputHeld) {
        if (!(kind - 2) * !(code - 1)) {
            phase = phase + !(phase - 1) - !(phase - 2);
            handled = _root.routeDesktopEditorPointer(phase, 1, desktopPointerX, desktopPointerY);
        }
        if (!(kind - 3) * !hostInput.get("control")) {
            var wheel = hostInput.get("wheel");
            handled = _root.routeDesktopEditorPointer(1, 4 + !!Math.max(0, 0 - wheel),
                desktopPointerX, desktopPointerY);
        }
    }
    return handled;
};
