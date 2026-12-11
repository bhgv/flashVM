// Copyright (c) 2026 bhgv
// EN: Draw one preview segment in fixed viewport pixels.
// RU: Нарисовать один сегмент предпросмотра в пикселях неподвижного холста.


// EN: Keep round stroke caps inside the paper. The packed point still uses
// the original logical coordinates for the finished contour.
// RU: Оставить круглые окончания внутри листа. Упакованная точка сохраняет
// исходные логические координаты для итогового контура.
function paintDesktopInkSample() {
    var beforeX = desktopInkX;
    var beforeY = desktopInkY;
    desktopInkRadius = desktopInkWidth / 2;
    desktopInkX = Math.max(desktopInkRadius, Math.min(desktopInkRight - desktopInkRadius, desktopVectorMouseX));
    desktopInkY = Math.max(desktopInkRadius, Math.min(desktopInkBottom - desktopInkRadius, desktopVectorMouseY));
    if (!(desktopInkCount - 1)) {
        beforeX = desktopInkX;
        beforeY = desktopInkY;
        desktopInkDotPainted = _root.paintDesktopInkDot();
        desktopInkStyled = desktopInkClip.lineStyle(desktopInkWidth, desktopInkColor, 100);
        desktopInkMoved = desktopInkClip.moveTo(desktopInkX, desktopInkY);
    } else {
        desktopInkDrawn = desktopInkClip.lineTo(desktopInkX, desktopInkY);
    }
    var first = [];
    var last = [];
    first.x = Math.min(beforeX, desktopInkX) - desktopInkRadius;
    first.y = Math.min(beforeY, desktopInkY) - desktopInkRadius;
    last.x = Math.max(beforeX, desktopInkX) + desktopInkRadius;
    last.y = Math.max(beforeY, desktopInkY) + desktopInkRadius;
    var mapped = desktopInkClip.localToGlobal(first);
    var mapped = desktopInkClip.localToGlobal(last);
    var sweep = false;
    if (desktopInkNative) {
        var scale = desktopInkScale;
        var origin = desktopInkOrigin;
        sweep = [desktopInkSweep, desktopInkColor, desktopInkRadius * scale,
            origin.x + beforeX * scale, origin.y + beforeY * scale,
            origin.x + desktopInkX * scale, origin.y + desktopInkY * scale];
    }
    desktopInkPresented = _root.publishDesktopInk(desktopInkPane, true, first, last, sweep);
}
