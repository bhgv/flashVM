// Copyright (c) 2026 bhgv
// EN: Share the raster of a menu shape across buttons and scene snapshots.
// RU: Использовать растр оформления меню повторно для кнопок и снимков.

function paintDesktopChromeItem(target, width, height, recipe, selected) {
    var key = recipe + "/" + width + "/" + height + "/" + selected;
    var image = desktopChromeArt[key];
    if (!image) {
        desktopChromeClip = target;
        chromeWidth = width;
        chromeHeight = height;
        chromeSelected = selected * 1;
        if (!(recipe - 1)) {
            var button = _root.paintChromeToolScroll();
        }
        if (!(recipe - 2)) {
            var body = _root.paintChromeToolPalette();
        }
        if (!(recipe - 3)) {
            var tip = _root.paintChromeToolPointer();
        }
        desktopChromeClip = false;
        image = target.snapshotBitmap(width, height, 1, 1, 0, 0, true);
        if (image) {
            var cleared = target.clear();
            if (!(recipe - 1)) {
                desktopChromeArt[key] = image;
            }
        }
    }
    if (image) {
        var attached = target.attachBitmap(image, 0, "never", true);
    }
}
