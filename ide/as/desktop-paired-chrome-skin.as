// Copyright (c) 2026 bhgv
// EN: Share chrome rasters across controls, floating windows and scene snapshots.
// RU: Использовать общие растры оформления для кнопок, окон и снимков.

// EN: Apply a shared recipe to target at the given pixel size and selected state.
// RU: Применить общее оформление к target с указанным размером и выделением.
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
        if (!(recipe - 4)) {
            chromeActive = chromeSelected;
            chromeMiniature = 0;
            chromePreviewScale = 1;
            chromePreviewWidth = width;
            var card = _root.paintChromeWindowCard();
            var title = _root.paintChromeWindowHeader();
        }
        desktopChromeClip = false;
        image = target.snapshotBitmap(width, height, 1, 1, 0, 0, true);
        if (image) {
            var cleared = target.clear();
            desktopChromeArt[key] = image;
        }
    }
    if (image) {
        var attached = target.attachBitmap(image, 0, "never", true);
    }
}
