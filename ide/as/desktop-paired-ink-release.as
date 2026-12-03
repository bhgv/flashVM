// Copyright (c) 2026 bhgv
// EN: Freeze a gesture before publishing its protocol fragments.
// RU: Зафиксировать жест перед публикацией его фрагментов.


// EN: Reserve the final logical point (last inside the page if released outside).
// Keep the preview until a replacement scene is published.
// RU: Сохранить последнюю точку внутри листа при отпускании за его пределами.
// Оставить предпросмотр до публикации следующего снимка.
function releaseDesktopInk() {
    if (!desktopInkInside) {
        desktopPointerOffset = desktopInkLastPoint;
    }
    desktopInkSampled = _root.appendDesktopInkSample();
    if (desktopInkInside) {
        desktopInkPainted = _root.paintDesktopInkSample();
    }
    desktopInkPoints = desktopInkSamples;
    if (!desktopInkPane._desktopVector) {
        desktopInkPoints = desktopInkSamples.join("");
    }
    desktopInkSamples = false;
    desktopInkStride = 11;
    desktopInkFormat = "t";
    var ink = [];
    ink.ready = true;
    ink.width = ("0x" + desktopInkStyle.substr(16, 8)) * 1;
    if (desktopInkPane._desktopVector) {
        var parked = _root.parkDesktopSVGInk(ink);
    } else {
        if (!(desktopInkTool - 1)) {
            ink.task = _root.prepareDesktopBrush(desktopInkPoints);
            if (ink.task) {
                ink.ready = false;
                var watching = _root.watchDesktopBrush(ink);
            }
        }
        desktopInkPreparing = ink;
        var queued = _root.collectDesktopInk();
    }
}
