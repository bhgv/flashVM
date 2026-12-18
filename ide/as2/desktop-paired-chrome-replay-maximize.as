// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.

function replayDesktopMaximize() {
    var changed = false;
    if (!hostInput.get("dragKey")) {
        var key = 1;
        while (Math.max(0, desktopMaximizePending.length - key)) {
            var pending = desktopMaximizePending[key];
            if (pending) {
                var pane = _root.desktopRootWindow(key);
                if (!(!pane) * !(pane._desktopMaximized - !pending[0])) {
                    var applied = _root.showDesktopMaximize(pane, key, pending[0]);
                    changed = true;
                }
            }
            key = key + 1;
        }
    }
    return changed;
}
