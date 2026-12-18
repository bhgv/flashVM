// Copyright (c) 2026 bhgv

function beginDesktopChrome(kind, code, down, x, y, hit) {
    var consumed = false;
    var left = !Math.max(0, x - 79) * !Math.max(0, 8 - y);
    var right = !Math.max(0, desktopFrontWidth - 60 - x) * !Math.max(0, 0 - y);
    var rail = desktopFront.getInstanceAtDepth(4);
    var map = !Math.max(0, rail.item60._y - y);
    if (!(kind - 3)) {
        consumed = _root.wheelDesktopChrome(x, y, hit, left, right, map);
    } else {
        var mouse = !(kind - 2);
        var touch = !(kind - 8);
        var group = touch * (!(code - 2) + !(code - 3));
        if (down * (mouse * (!(code - 1) + !(code - 2)) + group)) {
            if (group * desktopChromeTouchRegion) {
                left = !(desktopChromeTouchRegion - 3);
                right = !(desktopChromeTouchRegion - 4);
            }
            var debug = false;
            if (mouse && code == 1) {
                debug = _root.desktopDebugMirrorAt(x, y);
            }
            if (debug) {
                var shown = _root.revealDesktopDebugWindow(debug);
                consumed = true;
            } else {
                consumed = _root.pressDesktopChrome(kind, code, x, y, hit, left, right, map);
            }
        }
    }
    return consumed;
}
