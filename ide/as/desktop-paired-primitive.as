// Copyright (c) 2026 bhgv
// EN: Translate a chrome recipe's generic operations to standard MovieClip drawing.
// RU: Перевести графические операции оформления в стандартные команды MovieClip.

// EN: Apply one operation to the current local clip. Coordinates are relative to that clip.
// RU: Выполнить операцию в текущем клипе. Координаты отсчитываются от его начала.
function paintDesktopPrimitive(operation) {
    var clip = desktopChromeClip;
    if (!operation.indexOf("clear")) {
        desktopPaint = clip.clear();
    }
    if (!operation.indexOf("box")) {
        desktopPaint = clip.clear();
        ideDraw.x = 0;
        ideDraw.y = 0;
        ideDraw.radius = Math.min(7, Math.min(ideDraw.w, ideDraw.h) / 4);
        ideDraw.stroke = 2 * !(!ideDraw.border);
        ideDraw.alpha = 100;
        ideDraw.filled = 1;
        desktopPaint = _root.paintDesktopRound();
    }
    if (!operation.indexOf("round")) {
        desktopPaint = _root.paintDesktopRound();
    }
    if (!operation.indexOf("rect")) {
        var x = ideDraw.x;
        var y = ideDraw.y;
        var right = x + ideDraw.w;
        var bottom = y + ideDraw.h;
        desktopPaint = clip.lineStyle();
        desktopPaint = clip.beginFill(ideDraw.color, ideDraw.alpha);
        desktopPaint = clip.moveTo(x, y);
        desktopPaint = clip.lineTo(right, y);
        desktopPaint = clip.lineTo(right, bottom);
        desktopPaint = clip.lineTo(x, bottom);
        desktopPaint = clip.lineTo(x, y);
        desktopPaint = clip.endFill();
    }
    if (!operation.indexOf("begin")) {
        desktopPaint = clip.lineStyle();
        desktopPaint = clip.beginFill(ideDraw.color, ideDraw.alpha);
    }
    if (!operation.indexOf("move")) {
        desktopPaint = clip.moveTo(ideDraw.x, ideDraw.y);
    }
    if (!operation.indexOf("line")) {
        desktopPaint = clip.lineTo(ideDraw.x, ideDraw.y);
    }
    if (!operation.indexOf("end")) {
        desktopPaint = clip.endFill();
    }
}
