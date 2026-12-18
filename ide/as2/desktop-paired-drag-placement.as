// Copyright (c) 2026 bhgv
// EN: Resolve a drag into a new position on the local MovieClip table.
// RU: Определить новое положение окна на локальном столе MovieClip.


// EN: Apply the delta and store the exact screen shift for the raster worker.
// RU: Применить смещение и сохранить точный экранный сдвиг для потока растера.
function placeDesktopDrop(pane, drop) {
    drop.shiftX = 0;
    drop.shiftY = 0;
    if (pane) {
        if (drop.shelf) {
            pane._visible = false;
            var hidden = _root.syncDesktopScenePaletteVisibility();
        } else {
            var scale = desktopFrontTableScale;
            var percent = Math.floor((scale * 1000 + 5) / 10);
            var dx = (drop.sample[0] - drop.startX) * 100 / percent;
            var dy = (drop.sample[1] - drop.startY) * 100 / percent;
            dx = Math.floor(Math.max(dx, 0)) - Math.floor(Math.max(0 - dx, 0));
            dy = Math.floor(Math.max(dy, 0)) - Math.floor(Math.max(0 - dy, 0));
            var x = pane._x;
            var y = pane._y;
            var position = _root.desktopWindowPosition(pane, x + dx, y + dy);
            pane._x = position[0];
            pane._y = position[1];
            drop.shiftX = (pane._x - x) * scale;
            drop.shiftY = (pane._y - y) * scale;
            var raised = _root.raiseDesktopWindow(pane, false);
        }
    }
}
