// Copyright (c) 2026 bhgv
// EN: Paint diagnostic spans and an arrow tooltip over the preserved source viewport.
// RU: Рисовать диапазоны ошибки и подсказку со стрелкой поверх исходного окна.


// EN: Fit one diagnostic bubble in the pane and point it at the text edge.
// RU: Вписать подсказку в окно и направить стрелку на границу текста.
paintDesktopDiagnosticBubble = function(pane, clip, note, point) {
    var width = Math.max(48, Math.min(390, pane._hitWidth - 12, Math.max(170, note.length * 5 + 18)));
    var text = _root.desktopCodeText(clip, "message", 2, 8, 4, width - 16, 92, 5578272);
    text.multiline = true;
    text.wordWrap = true;
    text.text = note;
    var height = Math.min(98, Math.max(24, text.textHeight + 10));
    var x = Math.max(6, Math.min(pane._hitWidth - width - 6, point[0] - 18));
    var y = point[1] - height - 7;
    var below = y < 25;
    if (below) {
        y = Math.min(pane._hitHeight - height - 5, point[1] + point[2] + 7);
    }
    y = Math.max(25, y);
    var fill = _root.paintDesktopSVGRect(clip, x, y, width, height, 16771824);
    var stripe = _root.paintDesktopSVGRect(clip, x, y, 3, height, 12531998);
    text._x = x + 8;
    text._y = y + 4;
    text._height = height - 7;
    var base = y + height;
    var tip = point[1];
    if (below) {
        base = y;
        tip = point[1] + point[2];
    }
    if (point[2] > 0) {
        var arrow = _root.paintDesktopDiagnosticArrow(clip, Math.max(x + 10, Math.min(x + width - 10, point[0])),
            base, point[0], tip);
    }
    clip._desktopDiagnosticTip = [x, y, width, height, point[0], tip];
};


// EN: Draw the callout triangle in pane coordinates, sharing the message's fill.
// RU: Нарисовать треугольник-указатель в координатах окна цветом подсказки.
paintDesktopDiagnosticArrow = function(clip, center, base, x, y) {
    var fill = clip.beginFill(16771824, 100);
    var start = clip.moveTo(center - 6, base);
    var tip = clip.lineTo(x, y);
    var end = clip.lineTo(center + 6, base);
    var closed = clip.lineTo(center - 6, base);
    var painted = clip.endFill();
};
