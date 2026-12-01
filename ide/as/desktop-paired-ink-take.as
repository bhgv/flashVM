// Copyright (c) 2026 bhgv
// EN: Keep an admitted brush contact local between press and release.
// RU: Обрабатывать принятый контакт кисти локально от нажатия до отпускания.

function takeDesktopInk(kind, code, phase) {
    var handled = false;
    var active = !(!desktopInkClip) * !desktopInkPreparing * !desktopInkSending * desktopReady;
    if (active * !(kind - 8) * !(code - 6)) {
        var discarded = _root.discardDesktopInk();
        var painted = _root.publishDesktopInk();
        handled = true;
    }
    if (active * !(kind - 2) * !(code - 1) * (phase - 2)) {
        var vector = !(!desktopPointerPane) * (desktopFrontVectorSlots.indexOf("|" + desktopPointerId + "|") + 1);
        desktopPointerCode = 1;
        desktopPointerPhase = 3 - phase + 3 * !(phase - 3);
        desktopPointerTime = hostInput.get("timeMs");
        desktopPointerOffset = 0 - 1;
        if (vector) {
            var placed = _root.routeDesktopVectorPointer();
        }
        desktopInkConsumed = false;
        var routed = _root.routeDesktopInk();
        handled = desktopInkConsumed;
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
}
