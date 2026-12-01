// Copyright (c) 2026 bhgv
// EN: Reconcile local placements against the next committed Dis scene.
// RU: Согласовать локальные положения со следующим снимком Dis.


// EN: Remove acknowledged transactions. Reapply later local drops to
// newly created clips in FIFO order before the scene becomes visible.
// RU: Удалить подтверждённые жесты. Применить последующие переносы к новым
// клипам в порядке очереди до показа снимка.
function replayDesktopDrops(acknowledged, scene, scale) {
    var retired = _root.acknowledgeDesktopDrops(acknowledged);
    var index = 0;
    var table = scene.getInstanceAtDepth(2);
    while (Math.max(0, desktopDragQueue.length - index)) {
        var drop = desktopDragQueue[index];
        var placed = _root.placeDesktopDrop(table["item" + drop.key], drop, scale);
        index = index + 1;
    }
}
