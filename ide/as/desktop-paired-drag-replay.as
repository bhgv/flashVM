// Copyright (c) 2026 bhgv
// EN: Present the latest local positions over incoming scene changes.
// RU: Наложить последние локальные положения на поступившие изменения сцены.


// EN: Add the newest absolute placements after staging the remote scene.
// RU: Добавить свежие абсолютные положения после подготовки удалённой сцены.
function replayDesktopDrops(acknowledged, scene) {
    var retired = _root.acknowledgeDesktopDrops(acknowledged);
    var index = 0;
    var table = _root.desktopLayer(scene, 2);
    while (Math.max(0, desktopDragQueue.length - index)) {
        var drop = desktopDragQueue[index];
        var pane = table["item" + drop.key];
        if (pane) {
            pane._x = drop.x;
            pane._y = drop.y;
            pane._visible = !drop.hidden;
            if (drop.zoom) {
                var scaled = _root.scaleDesktopWindow(pane, drop.zoom, desktopWidth);
            }
            if (!drop.hidden) {
                var raised = _root.raiseDesktopWindow(pane, false);
            }
        }
        index = index + 1;
    }
}
