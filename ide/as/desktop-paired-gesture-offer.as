// Copyright (c) 2026 bhgv
// EN: Continue local owners using an offered pointer transition.
// RU: Продолжить локальный захват по предложенному событию указателя.


// EN: Return whether the offered kind/code/phase was consumed.
// RU: Вернуть, принято ли предложенное событие с видом, кнопкой и фазой.
offerDesktopPointer = function(kind, code, phase, allowPress) {
    var handled = false;
    if (allowPress && desktopWelcome && (!desktopCrashReport || desktopCrashReport.closed)) {
        handled = _root.routeDesktopWelcome(kind, code, phase, hostInput.get("x"), hostInput.get("y"));
    } else {
        if (allowPress) {
            desktopPointerX = hostInput.get("x");
            desktopPointerY = hostInput.get("y");
            var held = _root.observeDesktopClipHold(kind, code, phase, desktopPointerX, desktopPointerY);
            var heldCode = _root.observeDesktopCodeHold(kind, code, phase, desktopPointerX, desktopPointerY);
            if (desktopInkClip) {
                handled = _root.takeDesktopInk(kind, code, phase);
            }
            if (!handled && kind == 2 && phase == 2) {
                var cleared = _root.clearDesktopWatchTip();
                var unfocused = _root.unfocusDesktopSymbolSearchAt(desktopPointerX, desktopPointerY);
            }
            if (!handled && desktopDisplayDrag && _root.continueDesktopWatchDisplay(kind, code, phase, desktopPointerX, desktopPointerY)) {
                handled = hostInput.accept();
            }
            if (!handled && desktopShelfResize && _root.routeDesktopShelfResize(false, kind, code, phase, desktopPointerX, desktopPointerY)) {
                handled = hostInput.accept();
            }
            var down = (kind == 2 && phase == 2) || (kind == 8 && phase == 1);
            if (!handled && _root.releaseDesktopSVGMovie(kind, code, phase, down, desktopPointerX, desktopPointerY)) {
                handled = hostInput.accept();
            }
            if (!handled && kind == 2 && !code && phase == 1) {
                var picked = _root.pickDesktopPane();
                var editor = _root.desktopCodePointerEditor();
                var diagnostic = _root.hoverDesktopEditorDiagnostic(editor, desktopPointerX, desktopPointerY);
                var value = _root.hoverDesktopDebugSource(editor, desktopPointerX, desktopPointerY);
                var watchTip = _root.hoverDesktopWatch(desktopPointerPane, desktopPointerX, desktopPointerY);
                var tip = _root.hoverDesktopSVGToolHint(desktopPointerPane._desktopVector, desktopPointerX, desktopPointerY);
                if (desktopSVGMovieHover || desktopPointerPane._desktopNote.preview.sceneMovie) {
                    var hovered = _root.hoverDesktopSVGMovie(desktopPointerPane._desktopNote.preview,
                        desktopPointerX, desktopPointerY);
                }
                handled = hostInput.accept();
            }
            if (!handled) {
                var value = _root.clearDesktopDebugTip();
                var watchTip = _root.clearDesktopWatchTip();
                var hint = _root.clearDesktopSVGToolHint();
            }
            if (!handled && desktopChromeCapture && ((kind != 8 && phase == 1) || (kind == 8 && phase == 2))) {
                var dragged = _root.continueDesktopChrome(kind, code, false, true, false,
                    desktopPointerX, desktopPointerY, 0);
                if (dragged) {
                    handled = hostInput.accept();
                }
            }
            if (!handled && !desktopMenuPending) {
                var picked = _root.pickDesktopPane();
                handled = _root.routeDesktopOfferedPointer(kind, code, phase);
            }
        }
    }
    return handled;
};
