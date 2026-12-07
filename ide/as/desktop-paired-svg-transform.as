// Copyright (c) 2026 bhgv
// EN: Pick and transform immutable SVG geometry on the editing worker.
// RU: Выбирать и преобразовывать неизменяемые контуры в потоке редактирования.


// EN: Apply the active edit and copied motion to one path coordinate.
// RU: Применить активную правку и параметры движения к одной координате пути.
desktopSVGTransformPoint = function(x, y, edit, p, pick, motion) {
    var grid = 1 + !(pick[0] + 1);
    var clamp = function(value, low, high, grid) {
        return Math.max(low, Math.min(high, Math.round(value * grid) / grid));
    };
    var start = edit[1];
    var mode = edit[2];
    var center = edit[3];
    var fixed = edit[4];
    var dx = motion[0];
    var dy = motion[1];
    var cosine = motion[2];
    var sine = motion[3];
    if (!(mode - 1) + !(mode - 4) * !(pick[0] - edit[5]) * !(pick[1] - edit[6])) {
        x = x + dx;
        y = y + dy;
    }
    if (!(mode - 2)) {
        if (start[0] - fixed[0]) {
            x = fixed[0] + (x - fixed[0]) * (p[0] - fixed[0]) / (start[0] - fixed[0]);
        }
        if (start[1] - fixed[1]) {
            y = fixed[1] + (y - fixed[1]) * (p[1] - fixed[1]) / (start[1] - fixed[1]);
        }
    }
    if (!(mode - 3)) {
        var sx = x - center[0];
        var sy = y - center[1];
        x = center[0] + sx * cosine - sy * sine;
        y = center[1] + sx * sine + sy * cosine;
    }
    var u = clamp(x, 0 - 4000, 5000, grid);
    var v = clamp(y, 0 - 2400, 3000, grid);
    var outside = Math.max(0, 0 - 4000 - Math.round(x)) + Math.max(0, Math.round(x) - 5000) +
        Math.max(0, 0 - 2400 - Math.round(y)) + Math.max(0, Math.round(y) - 3000);
    return [u, v, !!outside];
};


// EN: Transform the gesture's original path or apply its checked node changes.
// RU: Преобразовать исходный путь жеста или применить проверенные замены узлов.
desktopSVGTransform = function(edit, p, project, nodeChanges) {
    var shape = edit[0];
    var start = edit[1];
    var center = edit[3];
    var original = shape[3];
    var dx = p[0] - start[0];
    var dy = p[1] - start[1];
    var transformed = [];
    var valid = true;
    var pivot = shape[11];
    if (!(edit[2] - 4)) {
        // EN/RU: Share untouched commands / Сохранить общие неизменённые команды.
        transformed = original.slice();
        var at = 0;
        while (Math.max(0, nodeChanges.length - at)) {
            var change = nodeChanges[at];
            var index = change[0];
            var position = change[1];
            var node = transformed[index].slice();
            node[position] = change[2];
            node[position + 1] = change[3];
            transformed[index] = node;
            at = at + 1;
        }
    } else {
        var angle = Math.atan2(p[1] - center[1], p[0] - center[0])
            - Math.atan2(start[1] - center[1], start[0] - center[0]);
        var cosine = Math.cos(angle);
        var sine = Math.sin(angle);
        var motion = [dx, dy, cosine, sine];
        if (!!pivot + !(edit[2] - 3)) {
            if (!pivot) {
                pivot = center;
            }
            var moved = project(pivot[0], pivot[1], edit, p, [0 - 1, 0], motion);
            pivot = [moved[0], moved[1]];
        }
        var at = 0;
        while (Math.max(0, original.length - at)) {
            var node = original[at].slice();
            var pairs = 1 + !(node[0] - 2) + 2 * !(node[0] - 3) - !(node[0] - 4);
            var part = 0;
            while (Math.max(0, pairs - part)) {
                var pos = 1 + 2 * part;
                var x = node[pos];
                var y = node[pos + 1];
                var point = project(x, y, edit, p, [at, pos], motion);
                valid = valid * !(point[2] * Math.max(0, edit[7].length - 1));
                node[pos] = point[0];
                node[pos + 1] = point[1];
                part = part + 1;
            }
            var added = transformed.push(node);
            at = at + 1;
        }
    }
    var changed = false;
    if (valid) {
        changed = shape.slice();
        changed[3] = transformed;
        changed[5] = 0;
        if (pivot) {
            changed[11] = pivot;
        }
    }
    return changed;
};
