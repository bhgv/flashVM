// Copyright (c) 2026 bhgv
// EN: Reconcile local placements against the next committed Dis scene.
// RU: Согласовать локальные положения со следующим снимком Dis.


// EN: Remove the acknowledged transaction. Reapply later local drops to
// newly created clips in FIFO order before the scene becomes visible.
// RU: Удалить подтверждённый жест. Применить последующие переносы к новым
// клипам в порядке очереди до показа снимка.
function replayDesktopDrops(acknowledged, scene, scale) {
    if (!(!desktopDragInFlight) * !(desktopDragInFlight.sequence - acknowledged)) {
        var committed = desktopDragQueue.shift();
        desktopDragInFlight = false;
    }
    var index = 0;
    var table = scene.getInstanceAtDepth(2);
    while (Math.max(0, desktopDragQueue.length - index)) {
        var drop = desktopDragQueue[index];
        var placed = _root.placeDesktopDrop(table["item" + drop.key], drop, scale);
        index = index + 1;
    }
}
