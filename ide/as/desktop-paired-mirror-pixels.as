// Copyright (c) 2026 bhgv
// EN: Attach a fitted, clipped raster of the staged source to the mirror holder.
// RU: Добавить масштабированный и обрезанный растр исходного клипа в зеркало.


// EN: Fit a real clip in its card. The snapshot surface clips any scrolled portion.
// RU: Вписать настоящий клип в карточку. Растр обрезает вышедшую за полку часть.
function paintDesktopMirrorPixels(mirror) {
    desktopMirror = mirror.source;
    var resolved = _root.resolveDesktopMirror();
    if (desktopMirrorSource) {
        var fit = Math.min(mirror.fitWidth / desktopSourceWidth, mirror.fitHeight / desktopSourceHeight);
        fit = Math.min(1, fit);
        var shiftX = (mirror.width - fit * desktopSourceWidth) / 2;
        var shiftY = mirror.top - mirror.crop + (mirror.fitHeight - fit * desktopSourceHeight) / 2;
        var pixels = desktopMirrorSource.snapshotBitmap(mirror.width, mirror.height, fit, fit, shiftX, shiftY, true);
        if (pixels) {
            var attached = mirror.target.attachBitmap(pixels, 1, "never", false);
        }
    }
}
