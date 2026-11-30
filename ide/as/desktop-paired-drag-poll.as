// Copyright (c) 2026 bhgv
// EN: Continue local captures while the ordinary channel is busy.
// RU: Продолжать локальный захват, пока занят основной канал.


// EN: Consume a native release or, when allowPress is true, try the ordered
// head press against the visible MovieClip tree. Other input remains queued.
// RU: Принять нативное отпускание или, если allowPress, проверить первое
// нажатие по показанному дереву MovieClip. Другой ввод остаётся в очереди.
function pollDesktopDrag(allowPress) {
    var kind = hostInput.take(true);
    var handled = false;
    if (kind) {
        var key = hostInput.get("dragDrop");
        if (key) {
            var finished = _root.finishDesktopDrag(key);
            handled = true;
        } else {
            if (allowPress * !desktopResizePending * Math.max(0, 16 - desktopDragQueue.length)) {
                desktopPointerX = hostInput.get("x");
                desktopPointerY = hostInput.get("y");
                desktopPointerPhase = 1;
                desktopPointerCode = 1 + 5 * !(kind - 8);
                var picked = _root.pickDesktopPane();
                handled = _root.startDesktopDrag(false);
            }
        }
    }
    return handled;
}
