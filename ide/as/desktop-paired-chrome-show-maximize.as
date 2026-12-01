// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.

function showDesktopMaximize(pane, key, desired) {
    var overlay = !(pane._parent.getDepth() - 5);
    if (desired) {
        if (!overlay) {
            desktopMaximizedWindows[key] = [pane._x, pane._y, pane._xscale, pane._yscale,
                pane._hitWidth, pane._hitHeight];
        }
        var left = [];
        left.x = 84;
        left.y = 48;
        var right = [];
        right.x = desktopFrontWidth - 68;
        right.y = desktopFrontHeight - 12;
        var mapped = pane._parent.globalToLocal(left);
        var mapped = pane._parent.globalToLocal(right);
        pane._x = left.x;
        pane._y = left.y;
        pane._xscale = (right.x - left.x) * 100 / pane._hitWidth;
        pane._yscale = (right.y - left.y) * 100 / pane._hitHeight;
    } else {
        var saved = desktopMaximizedWindows[key];
        if (!saved) {
            var grid = _root.desktopWindowGrid(key, desktopFrontWidth);
            saved = [grid[0], grid[1], 100, 100, grid[2], 252];
        }
        var scale = desktopFrontTableScale;
        pane._x = saved[0] * (1 + overlay * (scale - 1)) + overlay * desktopFrontTableX;
        pane._y = saved[1] * (1 + overlay * (scale - 1)) + overlay * desktopFrontTableY;
        pane._xscale = saved[2];
        pane._yscale = saved[3];
        if (overlay) {
            pane._xscale = saved[4] * saved[2] * scale / pane._hitWidth;
            pane._yscale = saved[5] * saved[3] * scale / pane._hitHeight;
        }
    }
    pane._desktopMaximized = desired;
    var raised = _root.raiseDesktopWindow(pane, false);
}
