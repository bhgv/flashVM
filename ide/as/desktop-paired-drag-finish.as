// Copyright (c) 2026 bhgv
// EN: Commit one native window drop.
// RU: Зафиксировать перенос окна.


// EN: Release the capture with the matching native key. Publish the local
// MovieClip placement and keep the endpoints queued until Dis acknowledges.
// RU: Завершить захват с указанным ключом. Показать положение MovieClip
// и хранить координаты в очереди до подтверждения Dis.
function finishDesktopDrag(key) {
    if (!(!desktopActiveDrag) * !(desktopActiveDrag.key - key)) {
        var drop = desktopActiveDrag;
        desktopActiveDrag = false;
        var endX = Math.floor(hostInput.get("x"));
        var endY = Math.floor(hostInput.get("y"));
        drop.sample = [endX, endY];
        drop.shelf = !(Math.min(endX, 79) - endX) * !(Math.max(endY, 48) - endY);
        var placed = _root.placeDesktopDrop(drop.pane, drop, desktopFrontTableScale);
        drop.pane = false;
        var queued = desktopDragQueue.push(drop);
        var processor = desktopPaneWorkers[key];
        if (processor) {
            var delivered = processor.submit(drop);
        } else {
            drop.reply = [];
            drop.reply.status = 1;
        }
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation, false, drop.shiftX, drop.shiftY);
    }
}
