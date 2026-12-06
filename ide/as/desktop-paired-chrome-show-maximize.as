// Copyright (c) 2026 bhgv
// EN: Preview a maximize or restore on the same table layer as other windows.
// RU: Показать разворот или восстановление в общем слое окон стола.


// EN: Use the current table transform to fill the usable area once. The result
// moves with the table and keeps normal sibling stacking.
// RU: Заполнить видимую область по текущему преобразованию стола. Окно
// перемещается вместе со столом в общем порядке отрисовки.
function showDesktopMaximize(pane, key, desired) {
    if (desired) {
        desktopMaximizedWindows[key] = [pane._x, pane._y, pane._xscale, pane._yscale,
            pane._hitWidth, pane._hitHeight];
        var left = _root.desktopCodeLocal(pane._parent, 84, 48);
        var right = _root.desktopCodeLocal(pane._parent, desktopFrontWidth - 68, desktopFrontHeight - 12);
        pane._x = left.x;
        pane._y = left.y;
        pane._xscale = (right.x - left.x) * 100 / pane._hitWidth;
        pane._yscale = (right.y - left.y) * 100 / pane._hitHeight;
    } else {
        var saved = desktopMaximizedWindows[key];
        if (saved) {
            pane._x = saved[0];
            pane._y = saved[1];
            pane._xscale = saved[4] * saved[2] / pane._hitWidth;
            pane._yscale = saved[5] * saved[3] / pane._hitHeight;
        }
    }
    pane._desktopMaximized = desired;
    var raised = _root.raiseDesktopWindow(pane, false);
}
