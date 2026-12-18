// Copyright (c) 2026 bhgv
// EN: Pick artwork and track object and anchor selection in the document worker.
// RU: Выбирать рисунок и хранить выделение фигур и узлов в потоке документа.


// EN: Install combined bounds and return the gesture's press and marquee functions.
// RU: Подключить общую рамку и вернуть обработчики нажатия и выделения рамкой.
desktopSVGSelection = function(model, bounds, anchor, candidate, marquee, objectTools) {
    // EN: Pick in object mode so the accepted selection is visible even from a drawing tool.
    // RU: Выбирать в режиме объектов, чтобы выделение было видно и после инструмента рисования.
    model.contextSelection = function(x, y, radius) {
        var tool = model.tool;
        model.tool = 6;
        var index = candidate([x, y], radius);
        var selected = model.picked();
        if ((index + 1) * !(model.selectionIndex(selected, index) + 1)) {
            model.select([index]);
        }
        if (!(index + 1) * !selected.length) {
            model.tool = tool;
        }
    };


    // EN: Return the combined bounds for indices in the current exposure.
    // RU: Вернуть общую рамку фигур текущей экспозиции по их индексам.
    model.selectionBounds = function(indices) {
        var result = [5000, 3000, 0 - 4000, 0 - 2400];
        var at = 0;
        while (Math.max(0, indices.length - at)) {
            var box = bounds(model.shapes[indices[at]]);
            result = [Math.min(result[0], box[0]), Math.min(result[1], box[1]),
                Math.max(result[2], box[2]), Math.max(result[3], box[3])];
            at = at + 1;
        }
        return result;
    };


    // EN/RU: Check a handle's hit radius / Проверить радиус попадания в ручку.
    var near = function(p, x, y, radius) {
        var dx = p[0] - x;
        var dy = p[1] - y;
        return !Math.max(0, dx * dx + dy * dy - radius * radius);
    };


    var makeObjects = objectTools[1];
    var objects = makeObjects(model, candidate, near, objectTools[0]);


    // EN: Start a handle drag or a box selection of anchors on one path.
    // RU: Начать движение ручки или выделение узлов одного пути рамкой.
    var nodes = function(p, radius, control) {
        var old = model.selected;
        var shape = model.shapes[old];
        var closest = [0 - 1, 1];
        if (!!shape * !shape[7]) {
            closest = anchor(shape[3], p, radius);
        }
        if (closest[0] + 1) {
            var index = closest[0];
            var component = closest[1];
            model.node = index;
            model.controlPoint = component;
            var marks = model.anchors;
            var member = model.selectionIndex(marks, index);
            if (control * !(component - 1)) {
                marks = marks.slice();
                if (member + 1) {
                    var removed = marks.splice(member, 1);
                } else {
                    var added = marks.push(index);
                }
                model.anchors = marks;
                model.node = 0 - 1;
                if (marks.length) {
                    model.node = marks[marks.length - 1];
                }
            } else {
                if (!(member + 1) + !!(component - 1)) {
                    model.anchors = [index];
                }
                model.edit = [shape, p, 4, [0, 0], [0, 0], index, component];
            }
        } else {
            var picked = candidate(p, radius);
            if (!!shape * !shape[7] * (!(picked + 1) + !(picked - old))) {
                var marks = [];
                if (control) {
                    marks = model.anchors;
                }
                model.marquee = [marks, true];
            } else {
                var indices = [];
                if (picked + 1) {
                    indices = [picked];
                }
                model.select(indices);
            }
        }
    };


    // EN: Arm the current tool at p with its pick radius, Control state and display scale.
    // RU: Запустить активный инструмент в точке p с радиусом выбора, состоянием Ctrl и масштабом.
    var begin = function(p, radius, control, scale) {
        model.edit = false;
        model.marquee = false;
        if (!(model.tool - 7)) {
            nodes(p, radius, control);
        } else {
            var unit = Math.min(8, radius / 14);
            if (scale) {
                unit = 1 / Math.max(scale, 1 / 8);
            }
            objects(p, radius, control, unit);
        }
    };
    return [begin, marquee];
};
