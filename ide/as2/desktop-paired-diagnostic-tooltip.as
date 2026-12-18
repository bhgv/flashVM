// Copyright (c) 2026 bhgv
// EN: Measure, place and draw the diagnostic balloon in its source pane.
// RU: Измерять, размещать и рисовать балун диагностики в окне исходника.


// EN: Retain the measured note and optional row anchors on the overlay.
// RU: Сохранить измеренное сообщение и необязательные точки строк на overlay.
prepareDesktopDiagnosticBubble = function(pane, overlay, note, anchors) {
    var limit = Math.max(28, Math.min(390, pane._hitWidth - 12));
    var bubble = overlay.createEmptyMovieClip("balloon", 1);
    bubble._visible = false;
    var text = _root.desktopCodeText(bubble, "message", 1, 8, 4, limit - 16, 104, 5578272);
    text.multiline = true;
    text.text = note;
    var width = Math.min(limit, Math.max(46, Math.ceil(text.textWidth) + 20));
    text._width = width - 16;
    text.wordWrap = true;
    overlay.anchors = anchors;
    overlay.noteSize = [width, Math.min(100, Math.max(24, Math.ceil(text.textHeight) + 11))];
};


// EN: Draw one continuous rounded outline. The two sides of the arrow meet
// on the same local X as its base center, above or below the balloon.
// RU: Нарисовать единый закруглённый контур. Кончик стрелки находится на том же
// локальном X, что и центр её основания, сверху либо снизу балуна.
drawDesktopDiagnosticBalloon = function(bubble, width, height, tail, below) {
    var radius = 5;
    var cleared = bubble.clear();
    var pen = bubble.lineStyle(1, 12531998, 100);
    var fill = bubble.beginFill(16771824, 100);
    var path = bubble.moveTo(radius, 0);
    if (tail && below) {
        path = bubble.lineTo(tail[0] - 5, 0);
        path = bubble.lineTo(tail[0], tail[1]);
        path = bubble.lineTo(tail[0] + 5, 0);
    }
    path = bubble.lineTo(width - radius, 0);
    path = bubble.curveTo(width, 0, width, radius);
    path = bubble.lineTo(width, height - radius);
    path = bubble.curveTo(width, height, width - radius, height);
    if (tail && !below) {
        path = bubble.lineTo(tail[0] + 5, height);
        path = bubble.lineTo(tail[0], tail[1]);
        path = bubble.lineTo(tail[0] - 5, height);
    }
    path = bubble.lineTo(radius, height);
    path = bubble.curveTo(0, height, 0, height - radius);
    path = bubble.lineTo(0, radius);
    path = bubble.curveTo(0, 0, radius, 0);
    var painted = bubble.endFill();
};


// EN: Apply a pane-local rectangle and arrow tip, or hide only the balloon.
// Return whether a redraw is needed. The source highlight remains on overlay.
// RU: Применить прямоугольник и кончик стрелки в координатах окна либо скрыть
// только балун. Вернуть признак перерисовки. Выделение остаётся на overlay.
placeDesktopDiagnosticBalloon = function(overlay, placement) {
    var previous = overlay._desktopDiagnosticTip;
    var changed = false;
    if ((placement || previous) && (!placement || !previous || placement.join("/") != previous.join("/"))) {
        var bubble = overlay.balloon;
        overlay._desktopDiagnosticTip = placement;
        bubble._visible = !!placement;
        if (placement) {
            bubble._x = placement[0];
            bubble._y = placement[1];
            bubble.message._height = placement[3] - 7;
            var tail = false;
            if (overlay.anchors) {
                tail = [placement[4] - placement[0], placement[5] - placement[1]];
            }
            var drawn = _root.drawDesktopDiagnosticBalloon(bubble, placement[2], placement[3], tail, placement[6]);
        }
        changed = true;
    }
    return changed;
};
