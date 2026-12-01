// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.

function desktopRootWindow(key) {
    var table = desktopFront.getInstanceAtDepth(2);
    var pane = table["item" + key];
    if (!pane) {
        var overlay = desktopFront.getInstanceAtDepth(5);
        pane = overlay["item" + key];
    }
    if (!pane._desktopWindowRoot) {
        pane = false;
    }
    return pane;
}
