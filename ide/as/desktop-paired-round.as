// Copyright (c) 2026 bhgv
// EN: Append a generic filled or stroked rounded rectangle to the current chrome clip.
// RU: Добавить скруглённый прямоугольник с заливкой или обводкой в текущий клип.

// EN: Use the copied ideDraw parameters, in local pixels and percent opacity.
// RU: Использовать параметры ideDraw в локальных пикселях и процентах прозрачности.
function paintDesktopRound() {
    if (Math.max(0, Math.min(ideDraw.w, ideDraw.h))) {
        var clip = desktopChromeClip;
        var x = ideDraw.x;
        var y = ideDraw.y;
        var right = x + ideDraw.w;
        var bottom = y + ideDraw.h;
        var radius = Math.min(ideDraw.radius, Math.min(ideDraw.w, ideDraw.h) / 2);
        var topLeft = x + radius;
        var topRight = right - radius;
        var leftTop = y + radius;
        var leftBottom = bottom - radius;
        if (ideDraw.stroke) {
            desktopPaint = clip.lineStyle(ideDraw.stroke, ideDraw.border, ideDraw.alpha);
        } else {
            desktopPaint = clip.lineStyle();
        }
        if (ideDraw.filled) {
            desktopPaint = clip.beginFill(ideDraw.color, ideDraw.alpha);
        }
        desktopPaint = clip.moveTo(topLeft, y);
        desktopPaint = clip.lineTo(topRight, y);
        desktopPaint = clip.curveTo(right, y, right, leftTop);
        desktopPaint = clip.lineTo(right, leftBottom);
        desktopPaint = clip.curveTo(right, bottom, topRight, bottom);
        desktopPaint = clip.lineTo(topLeft, bottom);
        desktopPaint = clip.curveTo(x, bottom, x, leftBottom);
        desktopPaint = clip.lineTo(x, leftTop);
        desktopPaint = clip.curveTo(x, y, topLeft, y);
        desktopPaint = clip.endFill();
    }
}
