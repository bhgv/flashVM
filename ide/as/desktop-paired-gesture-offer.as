// Copyright (c) 2026 bhgv
// EN: Continue local owners using an offered pointer transition.
// RU: Продолжить локальный захват по предложенному событию указателя.


// EN: Return whether the offered kind/code/phase was consumed.
// RU: Вернуть, принято ли предложенное событие с видом, кнопкой и фазой.
offerDesktopPointer = function(kind, code, phase, allowPress) {
    var handled = false;
    if (allowPress) {
        desktopPointerX = hostInput.get("x");
        desktopPointerY = hostInput.get("y");
        var held = _root.observeDesktopClipHold(kind, code, phase, desktopPointerX, desktopPointerY);
        var heldCode = _root.observeDesktopCodeHold(kind, code, phase, desktopPointerX, desktopPointerY);
        if (!(kind - 2) * !code * !(phase - 1)) {
            var picked = _root.pickDesktopPane();
            var tip = _root.hoverDesktopSVGToolHint(desktopPointerPane._desktopVector, desktopPointerX, desktopPointerY);
            if (!!desktopSVGMovieHover + !!desktopSVG[desktopSVGActive].sceneMovie) {
                var hovered = _root.hoverDesktopSVGMovie(desktopPointerPane._desktopVector,
                    desktopPointerX, desktopPointerY);
            }
            handled = hostInput.accept();
        }
        if (!handled) {
            var hint = _root.clearDesktopSVGToolHint();
            handled = _root.takeDesktopInk(kind, code, phase);
        }
        if (!handled * !!desktopChromeCapture * !(phase - 1 - !(kind - 8))) {
            var dragged = _root.continueDesktopChrome(kind, code, false, true, false,
                desktopPointerX, desktopPointerY, 0);
            if (dragged) {
                handled = hostInput.accept();
            }
        }
        if (!handled * !desktopMenuPending) {
            var picked = _root.pickDesktopPane();
            handled = _root.routeDesktopOfferedPointer(kind, code, phase);
        }
    }
    return handled;
};
