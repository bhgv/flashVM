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
            if (allowPress * (!(kind - 3) + !(kind - 8) * (!(code - 4) + !(code - 5)))) {
                var wheel = hostInput.get("wheel");
                var zoomIn = !(Math.abs(wheel) - wheel) * !(kind - 3) + !(code - 4) * !(kind - 8);
                handled = _root.takeDesktopWindowZoom(20 * zoomIn - 10);
            } else {
                if (allowPress) {
                    desktopPointerX = hostInput.get("x");
                    desktopPointerY = hostInput.get("y");
                    desktopPointerPhase = 1;
                    desktopPointerCode = 1 + 5 * !(kind - 8);
                    var picked = _root.pickDesktopPane();
                    handled = _root.startDesktopDrag(true);
                }
            }
        }
    }
    return handled;
}
