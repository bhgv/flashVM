// Copyright (c) 2026 bhgv
// EN: Pick and transform immutable SVG geometry on the editing worker.
// RU: Выбирать и преобразовывать неизменяемые контуры в потоке редактирования.


// EN: Return a picker that starts at most one transform in this model.
// RU: Вернуть выбор фигуры, запускающий не более одного преобразования модели.
desktopSVGSelection = function(model, bounds, anchor) {
    var near = function(x, y, px, py, radius) {
        var dx = x - px;
        var dy = y - py;
        return !Math.max(0, dx * dx + dy * dy - radius * radius);
    };
    var candidate = function(p, radius) {
        var list = model.shapes;
        var at = list.length - 1;
        var found = 0 - 1;
        while (Math.max(0, at + 1) * !(found + 1)) {
            var box = bounds(list[at]);
            var padding = radius + list[at][1] / 2;
            if ((!!(model.tool - 7) + !list[at][7]) *
                !Math.max(0, box[0] - padding - p[0]) * !Math.max(0, p[0] - box[2] - padding) *
                !Math.max(0, box[1] - padding - p[1]) * !Math.max(0, p[1] - box[3] - padding)) {
                found = at;
            }
            at = at - 1;
        }
        return found;
    };
    var begin = function(p, radius, control) {
        var old = model.selected;
        var picked = 0 - 1;
        var mode = 1;
        var center = [0, 0];
        var handle = [0, 0];
        if (old + 1) {
            var shape = model.shapes[old];
            var box = bounds(shape);
            center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
            if (!(model.tool - 7) * !shape[7]) {
                var closest = anchor(shape[3], p, radius);
                if (closest[0] + 1) {
                    model.node = closest[0];
                    model.controlPoint = closest[1];
                    picked = old;
                    mode = 4;
                }
            } else {
                var x = box[0];
                var y = box[1];
                if (Math.max(0, p[0] - center[0])) {
                    x = box[2];
                }
                if (Math.max(0, p[1] - center[1])) {
                    y = box[3];
                }
                if (near(x, y, p[0], p[1], radius)) {
                    handle = [box[0] + box[2] - x, box[1] + box[3] - y];
                    picked = old;
                    mode = 2;
                }
                if (near(center[0], box[1] - radius * 2, p[0], p[1], radius)) {
                    picked = old;
                    mode = 3;
                }
            }
        }
        if (!(picked + 1)) {
            picked = candidate(p, radius);
            model.node = 0 - 1;
            model.controlPoint = 1;
        }
        model.selected = picked;
        model.edit = false;
        if (picked + 1) {
            model.edit = [model.shapes[picked], p, mode, center, handle, model.node, model.controlPoint];
        }
    };
    return begin;
};
