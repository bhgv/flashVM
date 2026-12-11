// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function configureDesktopChrome(pan, scroll) {
    var shelf = desktopFront.getInstanceAtDepth(3);
    var right = desktopFront.getInstanceAtDepth(4);
    var bottom = right.item60._y;
    var shelfEnd = 8;
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var card = shelf["item" + (slot + 19)];
        if (card) {
            shelfEnd = Math.max(shelfEnd, card._desktopShelfY + card._hitHeight + 8);
        }
        slot = slot + 1;
    }
    var rim = shelf.item11.snapshotBitmap(80, 8, 1, 1, 0, 0, true);
    if (rim) {
        var cover = shelf.createEmptyMovieClip("shelfRim", 220);
        var drawn = cover.attachBitmap(rim, 0, "never", true);
    }
    var width = desktopFrontWidth;
    var height = desktopFrontHeight;
    var scale = desktopFrontTableScale;
    var tableLimit = Math.max(0, Math.floor(7 * height * scale) - height);
    var shelfLimit = Math.max(0, shelfEnd - height);
    var limits = [tableLimit, shelfLimit, Math.max(0, 368 - bottom)];
    var region = 2;
    while (region <= 4) {
        var lane = desktopChromeWorkers[region];
        if (lane.bounds[2] != limits[region - 2]) {
            lane.wheelTarget = undefined;
        }
        region = region + 1;
    }
    desktopChromeWorkers[2].bounds = [width, height, tableLimit, scale, bottom];
    desktopChromeWorkers[3].bounds = [width, height, shelfLimit, scale, bottom];
    desktopChromeWorkers[4].bounds = [width, height, Math.max(0, 368 - bottom), scale, bottom];
    desktopShelfOffset = Math.min(shelfLimit, desktopShelfOffset);
    var cards = _root.showDesktopShelf(desktopShelfOffset);
    var tools = _root.showDesktopMenu(desktopMenuOpen, desktopMenuBody, desktopMenuOffset);
    var submitted = _root.submitDesktopChrome(4, [0, 0, 0, 0]);
    if (!desktopTableOwned) {
        desktopLocalPan = pan;
        desktopLocalScroll = scroll;
        var submitted = _root.submitDesktopChrome(2, [5, pan, scroll, 0]);
    } else {
        var camera = _root.showDesktopTable(desktopLocalPan, desktopLocalScroll);
    }
    var maxed = _root.replayDesktopMaximize();
}
