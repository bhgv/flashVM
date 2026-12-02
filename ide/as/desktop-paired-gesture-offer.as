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
        if (!(kind - 2) * !code * !(phase - 1)) {
            handled = hostInput.accept();
        }
        if (!handled) {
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
