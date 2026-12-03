// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.


// EN: Find the window whose title owns a press at the stage point.
// RU: Найти окно, чей заголовок принимает нажатие в указанной точке сцены.
function desktopTitleAt(x, y) {
    var key = 0;
    var pane = desktopPointerPane;
    if (pane._desktopWindowRoot) {
        var point = [];
        point.x = x;
        point.y = y;
        var local = pane.globalToLocal(point);
        if (!Math.max(0, 0 - point.y) * Math.max(0, pane._desktopTitleHeight - point.y)) {
            key = pane._desktopWindowRoot;
            if (pane._desktopVector) {
                key = key * !_root.desktopSVGHeaderButton(pane, x, y);
            }
        }
    }
    return key;
}
