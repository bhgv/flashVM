// Copyright (c) 2026 bhgv
// EN: Draw the shared frame ruler and one compact exposure row per visible layer.
// RU: Рисовать общую шкалу кадров и компактную строку экспозиций каждого видимого слоя.

desktopSVGTimelineRowHeight = 19; // EN/RU: Screen pixels per layer row / экранные пиксели на строку.


// EN: Fit the frame cells and layer rows to the palette body and window height.
// RU: Вписать клетки кадров и строки слоёв в тело палитры и высоту окна.
desktopSVGTimelineGrid = function(width, height, layers) {
    var labels = Math.floor(Math.min(92, width / 4));
    var span = Math.max(1, width - labels - 18);
    var columns = Math.max(1, Math.min(12, Math.floor(span / 22)));
    var rows = Math.max(1, Math.min(layers, Math.floor((height - 162) / desktopSVGTimelineRowHeight)));
    return [labels, columns, Math.floor(span / columns), rows];
};


// EN: Mark labels, scripts and the adjacent frames of the active drawing aid.
// RU: Отметить метки, скрипты и соседние кадры активной подсказки на шкале.
paintDesktopSVGTimelineRuler = function(editor, panel, width, view, grid) {
    var left = _root.paintDesktopSVGSceneButton(panel, 20, "<", [0, 20, 18, 19], false);
    var right = _root.paintDesktopSVGSceneButton(panel, 21, ">", [width - 18, 20, 18, 19], false);
    var scripts = [];
    var at = 0;
    while (Math.max(0, view[9].length - at)) {
        scripts[view[9][at]] = true;
        at = at + 1;
    }
    var onion = _root.desktopSVGOnionActive(editor);
    at = 0;
    while (Math.max(0, grid[1] - at)) {
        var frame = editor.timelineOrigin + at;
        var cell = _root.paintDesktopSVGSceneButton(panel, 100 + frame, "" + frame,
            [grid[0] + at * grid[2], 20, grid[2], 19], !(frame - view[0]));
        var previous = !(frame - view[0] + 1);
        var next = !(frame - view[0] - 1);
        if (onion * (previous + next) * !Math.max(0, frame - view[4])) {
            var band = cell.createEmptyMovieClip("onionMark", 3);
            var mark = _root.paintDesktopSVGRect(band, 2, 1, Math.max(1, cell._hitWidth - 4), 2,
                desktopSVGOnionColors[next * 1]);
        }
        if (!!scripts[frame] + !!view[10][frame]) {
            var marks = cell.createEmptyMovieClip("frameMarks", 2);
            if (scripts[frame]) {
                var action = _root.paintDesktopSVGRect(marks, 2, 16, 5, 2, 14326036);
            }
            if (view[10][frame]) {
                var label = _root.paintDesktopSVGRect(marks, cell._hitWidth - 7, 16, 5, 2, 11705588);
            }
        }
        at = at + 1;
    }
};


// EN: Paint one selectable exposure cell, marking authored keys, motion and stops.
// RU: Нарисовать выбираемую клетку экспозиции с отметками ключей, движения и остановок.
paintDesktopSVGTimelineCell = function(panel, id, box, state) {
    var cell = panel.createEmptyMovieClip("frame" + id, id);
    cell._desktopIdentity = "" + id;
    cell._x = Math.floor(box[0]);
    cell._y = box[1];
    var width = Math.max(1, Math.floor(box[2]) - 2);
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var color = 15724527;
    if (state[0]) {
        color = 13950434;
    }
    if (state[1]) {
        color = 12048871;
        if (state[2]) {
            color = 16763501;
        }
    }
    var paper = _root.paintDesktopSVGRect(cell, 0, 0, width, 18, color);
    if (state[3]) {
        var point = Math.floor(width / 2) - 3;
        var key = _root.paintDesktopSVGRect(cell, point, 6, 6, 6, 4344913);
        if (state[4]) {
            var blank = _root.paintDesktopSVGRect(cell, point + 1, 7, 4, 4, color);
        }
    }
    if (state[5]) {
        var motion = _root.paintDesktopSVGRect(cell, 1, 15, Math.max(1, width - 2), 2, 4876488);
    }
    if (state[6]) {
        var stem = _root.paintDesktopSVGRect(cell, width - 4, 5, 2, 4, 4344913);
        var dot = _root.paintDesktopSVGRect(cell, width - 4, 10, 2, 2, 4344913);
    }
};


// EN: Map each displayed frame to its held key and place a stable hit cell.
// RU: Найти действующий ключ каждого кадра и разместить клетку с постоянным ID.
paintDesktopSVGTimelineLayer = function(editor, panel, view, grid, index, y) {
    var layer = view[2][index];
    var active = !(index - view[1]);
    var name = layer[0];
    if (!layer[1]) {
        name = "(" + name + ")";
    }
    var title = _root.paintDesktopSVGSceneButton(panel, 30 + index, name, [0, y, grid[0], 18], active);
    var keys = layer[2];
    var flags = layer[3];
    var blanks = layer[4];
    var key = 0;
    var column = 0;
    while (Math.max(0, grid[1] - column)) {
        var frame = editor.timelineOrigin + column;
        while (Math.max(0, keys.length - key - 1) * !Math.max(0, keys[key + 1] - frame)) {
            key = key + 1;
        }
        var exact = !(frame - keys[key]);
        var motion = flags[key] - 2 * Math.floor(flags[key] / 2);
        var shape = Math.floor(flags[key] / 4);
        var stopped = Math.floor(flags[key] / 2) - 2 * shape;
        var tween = (motion + shape) * Math.max(0, keys.length - key - 1);
        var populated = layer[1] * !blanks[key] * !Math.max(0, frame - view[4]);
        var id = 256 + 120 * index + frame;
        var cell = _root.paintDesktopSVGTimelineCell(panel, id, [grid[0] + grid[2] * column, y, grid[2]],
            [populated, !(frame - view[0]), active, exact, blanks[key], tween * layer[1], exact * stopped]);
        column = column + 1;
    }
};
