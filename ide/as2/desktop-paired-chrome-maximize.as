// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.

function toggleDesktopMaximize(key) {
    var pane = _root.desktopRootWindow(key);
    if (pane) {
        var desired = !pane._desktopMaximized * 1;
        desktopMaximizePending[key] = [desired];
        var queued = desktopChromeCommands.push([3, key, "" + desired]);
        var changed = _root.replayDesktopMaximize();
        if (changed) {
            desktopPresentation = desktopPresentation + 1;
            var published = hostInput.publishFrame(desktopPresentation);
        }
    }
}
