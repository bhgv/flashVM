// Copyright (c) 2026 bhgv

function wheelDesktopChrome(x, y, hit, left, right, map) {
    var consumed = false;
    if (!hostInput.get("control")) {
        var wheel = 0 - Math.round(hostInput.get("wheel") * 40 / 3);
        if (left + right * !map) {
            var scrolled = _root.submitDesktopChrome(3 + right, [4, 0, wheel, 0]);
            consumed = true;
        } else {
            var camera = desktopReady + !desktopLayoutBusy;
            if (camera * !(hit - 10) * !left * !right * !Math.max(0, 48 - y)) {
                var scrolled = _root.submitDesktopChrome(2, [4, 0, wheel, 0]);
                consumed = true;
            }
        }
    }
    return consumed;
}
