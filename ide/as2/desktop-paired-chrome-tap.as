// Copyright (c) 2026 bhgv
// EN: Toggle normal and maximized geometry locally after a title double tap.
// RU: Переключать нормальный и развёрнутый вид по двойному тапу заголовка.

function tapDesktopTitle(key, x, y, time) {
    var prior = desktopLastTitleTap;
    desktopLastTitleTap = [key, x, y, time];
    if (prior) {
        var elapsed = time - prior[3];
        if (!(key - prior[0]) * Math.max(0, elapsed) * !Math.max(0, elapsed - 420) *
            !Math.max(0, Math.abs(x - prior[1]) - 5) * !Math.max(0, Math.abs(y - prior[2]) - 5)) {
            desktopLastTitleTap = false;
            var toggled = _root.toggleDesktopMaximize(key);
        }
    }
}
