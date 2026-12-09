// Copyright (c) 2026 bhgv
// EN: Keep the chosen scroll surface for the whole contact group.
// RU: Сохранять выбранную область прокрутки до конца жеста.

function continueDesktopChrome(kind, code, down, motion, up, x, y, hit) {
    var consumed = false;
    var captured = desktopChromeCapture;
    var cancelled = kind == 8 && code == 6;
    if (cancelled) {
        desktopChromeTouchRegion = 0;
        if (captured) {
            desktopChromeTouchRegion = captured[0];
            if (captured[0] == 2) {
                var finished = _root.submitDesktopChrome(2, [3, captured[5], captured[6], 0]);
            } else {
                if (captured[0] == 5) {
                    var finished = _root.scrollDesktopMap(captured[5], captured[6], true);
                }
            }
            desktopChromeCapture = false;
            consumed = true;
        }
    }
    if (!cancelled && captured) {
        if (kind == captured[1] && code == captured[2] && (motion || up)) {
            var region = captured[0];
            if (region == 5) {
                var placed = _root.scrollDesktopMap(x, y, up);
            } else {
                if (region == 6) {
                    if (Math.abs(x - captured[3]) > 5 || Math.abs(y - captured[4]) > 5) {
                        captured[7] = 0;
                    }
                    if (up && captured[7]) {
                        var tapped = _root.tapDesktopTitle(captured[7], x, y, hostInput.get("timeMs"));
                    }
                } else {
                    var slot = 0;
                    if (up && kind == 2 && region == 3 && hit == captured[7] && hit >= 20 && hit <= 27) {
                        slot = hit - 19;
                    }
                    var moved = _root.submitDesktopChrome(region, [2 + up, x, y, slot]);
                }
            }
            captured[5] = x;
            captured[6] = y;
            if (up) {
                desktopChromeCapture = false;
            }
            consumed = true;
        }
    }
    if (desktopMenuRelease && (cancelled || (kind == 2 && code == 1 && !down))) {
        if (up || cancelled) {
            desktopMenuRelease = false;
        }
        consumed = true;
    }
    return consumed;
}
