// Copyright (c) 2026 bhgv
// EN: Commit one native window drop.
// RU: Зафиксировать перенос окна.


// EN: Send one checked endpoint pair on the ordinary pointer channel.
// RU: Отправить начальную и конечную позиции одним запросом указателя.
function finishDesktopDrag(key) {
    if (!(!desktopDragTask) * !(!key)) {
        desktopDragEndX = Math.floor(hostInput.get("x"));
        desktopDragEndY = Math.floor(hostInput.get("y"));
        var delivered = _root.desktopDragRelease(desktopDragEndX, desktopDragEndY);
        desktopDragRelease = false;
        desktopDragWaiting = true;
    }
}
