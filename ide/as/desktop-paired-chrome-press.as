// Copyright (c) 2026 bhgv
// EN: Select the local owner of a new contact by the displayed scene.
// RU: Выбирать локального владельца нового контакта по показанной сцене.

function pressDesktopChrome(kind, code, x, y, hit, left, right, map) {
    var consumed = false;
    var mouse = !(kind - 2);
    if (mouse * !(code - 1)) {
        var index = 1;
        while (Math.max(0, 12 - index) * (desktopMenuIds[index] - hit)) {
            index = index + 1;
        }
        var menuId = index * !(Math.min(11, index) - index) * right;
        if (desktopMenuOpen * !(Math.max(55, hit) - hit) * !(Math.min(88, hit) - hit)) {
            var parent = desktopPointerPane._parent;
            if (!(parent.getDepth() - 1) * !(parent._parent.getDepth() - desktopPaletteLayerDepth)) {
                menuId = hit * !(!(hit - 55) + !(hit - 71) + !(hit - 88));
                consumed = true;
            }
        }
        if (menuId + consumed + desktopMenuOpen) {
            var opened = _root.submitDesktopChrome(4, [8, x, y, menuId]);
        }
        if (menuId + consumed) {
            desktopMenuRelease = true;
            consumed = true;
        }
    }
    if (!consumed) {
        var region = 0;
        if (left) {
            region = 3;
            if (mouse * !(code - 1) * !desktopChromeWorkers[3].bounds[2]) {
                region = 0;
            }
        } else {
            if (right) {
                region = 4 + map;
            } else {
                var inTable = !Math.max(0, 48 - y);
                if (inTable * (!(hit - 10) + !hit + mouse * !(code - 2) + !(kind - 8) * !(code - 3))) {
                    region = 2;
                }
            }
        }
        var key = 0;
        if (!region * mouse * !(code - 1)) {
            key = _root.desktopTitleAt(x, y);
            if (key * desktopPointerPane._desktopMaximized) {
                region = 6;
            }
        }
        if (region) {
            if (!(region - 2) + !(region - 5)) {
                desktopTableOwned = true;
            }
            desktopChromeCapture = [region, kind, code, x, y, x, y, hit];
            desktopChromeTouchRegion = 0;
            if (!(region - 5)) {
                var placed = _root.scrollDesktopMap(x, y, false);
            } else {
                if (!(region - 6)) {
                    desktopChromeCapture[7] = key;
                } else {
                    var started = _root.submitDesktopChrome(region, [1, x, y, 0]);
                }
            }
            consumed = true;
        }
    }
    return consumed;
}
