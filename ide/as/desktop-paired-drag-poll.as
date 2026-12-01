// Copyright (c) 2026 bhgv
// EN: Continue local captures while the ordinary channel is busy.
// RU: Продолжать локальный захват, пока занят основной канал.


// EN: Consume a native release or try the ordered press/scale step against
// the visible MovieClip tree when allowPress is true.
// RU: Принять отпускание или, если allowPress, проверить первое нажатие
// либо масштабирование по показанному дереву MovieClip.
function pollDesktopDrag(allowPress) {
    var kind = hostInput.take(true);
    var handled = false;
    if (kind) {
        var key = hostInput.get("dragDrop");
        if (key) {
            var finished = _root.finishDesktopDrag(key);
            handled = true;
        } else {
            var code = hostInput.get("code");
            var phase = hostInput.get("phase");
            if (allowPress * !desktopMenuPending) {
                desktopPointerX = hostInput.get("x");
                desktopPointerY = hostInput.get("y");
                handled = _root.takeDesktopInk(kind, code, phase);
                if (!handled) {
                    var picked = _root.pickDesktopPane();
                    handled = _root.routeDesktopChrome(kind, code, phase, desktopPointerX, desktopPointerY);
                }
            }
            if (allowPress * !desktopMenuPending * !handled) {
                var wheelZoom = !(kind - 3) * hostInput.get("control");
                var pinch = !(kind - 8) * (!(code - 4) + !(code - 5));
                if (wheelZoom + pinch) {
                    var wheel = hostInput.get("wheel");
                    var zoomIn = !(Math.abs(wheel) - wheel) * wheelZoom + !(code - 4) * pinch;
                    handled = _root.takeDesktopWindowZoom(20 * zoomIn - 10);
                } else {
                    var mousePress = !(kind - 2) * !(code - 1) * !(phase - 2);
                    var touchPress = !(kind - 8) * !(code - 2) * !(phase - 1);
                    if (mousePress + touchPress) {
                        desktopPointerPhase = 1;
                        desktopPointerCode = 1 + 5 * !(kind - 8);
                        handled = _root.startDesktopDrag(true);
                    }
                }
            }
        }
    }
    return handled;
}
