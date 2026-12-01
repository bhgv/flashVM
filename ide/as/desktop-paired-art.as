// Copyright (c) 2026 bhgv
// EN: Reuse the native raster resource for static window and toolbar chrome.
// RU: Переиспользовать нативный растр постоянного оформления окон и панели.


// EN: One entry per item ID. Chrome depends on extent, role and style;
// labels, selection, vector contents and hit metadata belong to the live clip.
// RU: Одна запись на ID. Оформление зависит от размера, роли и стиля.
// Текст, выделение, векторы и геометрия попаданий остаются у живого клипа.
function paintDesktopArt() {
    var artKey = desktopWire.substr(77, 24) + (desktopBand * 1);
    var cachedArt = desktopArt[desktopId];
    if (!(!cachedArt) * !artKey.indexOf(cachedArt[0])) {
        var reused = desktopPane.attachBitmap(cachedArt[1], 0, "never", true);
        desktopLightLabel = cachedArt[2];
    } else {
        var painted = _root.paintDesktopTheme();
        if (Math.max(0, Math.min(desktopW, desktopH))) {
            var art = desktopPane.snapshotBitmap(desktopW, desktopH, 1, 1, 0, 0, true);
            if (art) {
                var cleared = desktopPane.clear();
                var attached = desktopPane.attachBitmap(art, 0, "never", true);
                desktopArt[desktopId] = [artKey, art, desktopLightLabel];
            }
        }
    }
}
