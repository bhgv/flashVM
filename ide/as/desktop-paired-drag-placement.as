// Copyright (c) 2026 bhgv
// EN: Apply an unacknowledged drag to the local MovieClip tree.
// RU: Применять ещё не подтверждённый перенос к локальному дереву MovieClip.


// EN: Apply one transaction's pixel delta to pane at the current table scale.
// A docked pane is hidden while waiting for the authoritative shelf.
// RU: Применить смещение жеста в пикселях к pane в масштабе стола.
// Убранная панель скрывается до обновления полки от Dis.
function placeDesktopDrop(pane, drop, scale) {
    if (pane) {
        if (drop.shelf) {
            pane._visible = false;
        } else {
            var percent = Math.floor((scale * 1000 + 5) / 10);
            var dx = (drop.sample[0] - drop.startX) * 100 / percent;
            var dy = (drop.sample[1] - drop.startY) * 100 / percent;
            pane._x = pane._x + Math.floor(Math.max(dx, 0)) - Math.floor(Math.max(0 - dx, 0));
            pane._y = pane._y + Math.floor(Math.max(dy, 0)) - Math.floor(Math.max(0 - dy, 0));
            var raised = _root.raiseDesktopWindow(pane, false);
        }
    }
}
