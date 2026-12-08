// Copyright (c) 2026 bhgv
// EN: Paint one noninteractive tooltip in the coordinate space of its owner.
// RU: Нарисовать неинтерактивную подсказку в координатах окна-владельца.


// EN: Place a multiline tooltip by a stage point. The caller owns its lifetime.
// RU: Поставить многострочную подсказку возле точки сцены. Временем жизни управляет вызывающий код.
paintDesktopTooltip = function(pane, name, depth, label, x, y) {
    var point = _root.desktopCodeLocal(pane, x, y);
    var width = Math.max(12, Math.min(350, pane._hitWidth - 8, Math.max(54, 6 * label.length + 10)));
    var clip = pane.createEmptyMovieClip(name, depth);
    var text = _root.desktopCodeText(clip, "value", 1, 5, 3, width - 10, 52, 2110501);
    text.wordWrap = true;
    text.multiline = true;
    text.text = label;
    var height = Math.min(58, Math.max(21, text.textHeight + 7));
    text._height = height - 4;
    clip._x = Math.max(4, Math.min(pane._hitWidth - width - 4, point.x + 14));
    clip._y = Math.max(26, Math.min(pane._hitHeight - height - 4, point.y + 17));
    var background = _root.paintDesktopSVGRect(clip, 0, 0, width, height, 16773827);
    return clip;
};
