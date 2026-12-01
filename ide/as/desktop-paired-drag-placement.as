// Copyright (c) 2026 bhgv
// EN: Apply an unacknowledged drag to the local MovieClip tree.
// RU: Применять ещё не подтверждённый перенос к локальному дереву MovieClip.


// EN: Apply one transaction's pixel delta to pane at the current table scale.
// Store the snapped screen displacement on drop for the native presentation.
// A docked pane is hidden while waiting for the authoritative shelf.
// RU: Применить смещение жеста в пикселях к pane в масштабе стола.
// Сохранить привязанный экранный сдвиг в drop для нативного показа.
// Убранная панель скрывается до обновления полки от Dis.
function placeDesktopDrop(pane, drop, scale) {
    drop.shiftX = 0;
    drop.shiftY = 0;
    if (pane) {
        if (drop.shelf) {
            pane._visible = false;
        } else {
            var percent = Math.floor((scale * 1000 + 5) / 10);
            var dx = (drop.sample[0] - drop.startX) * 100 / percent;
            var dy = (drop.sample[1] - drop.startY) * 100 / percent;
            dx = Math.floor(Math.max(dx, 0)) - Math.floor(Math.max(0 - dx, 0));
            dy = Math.floor(Math.max(dy, 0)) - Math.floor(Math.max(0 - dy, 0));
            pane._x = pane._x + dx;
            pane._y = pane._y + dy;
            drop.shiftX = dx * scale;
            drop.shiftY = dy * scale;
            var raised = _root.raiseDesktopWindow(pane, false);
        }
    }
}
