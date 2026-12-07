// Copyright (c) 2026 bhgv
// EN: Pick artwork and track object and anchor selection in the document worker.
// RU: Выбирать рисунок и хранить выделение фигур и узлов в потоке документа.


// EN: Install combined bounds and return the gesture's press and marquee functions.
// RU: Подключить общую рамку и вернуть обработчики нажатия и выделения рамкой.
desktopSVGSelection = function(model, bounds, anchor, candidate, marquee) {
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


    // EN: Start a shared transform, a marquee, or a modifier-click selection.
    // RU: Начать общее преобразование, выделение рамкой или щелчком с модификатором.
    var objects = function(p, radius, control) {
        var indices = model.picked();
        var picked = 0 - 1;
        var mode = 1;
        var center = [0, 0];
        var handle = [0, 0];
        model.pivotDraft = false;
        if (indices.length * !control) {
            var box = model.selectionBounds(indices);
            center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
            if (!(indices.length - 1)) {
                center = model.rotationCenter(model.shapes[model.selected], box);
                if (near(p, center[0], center[1], radius * 3 / 7)) {
                    model.pivotMode = true;
                    picked = model.selected;
                    mode = 5;
                } else {
                    model.pivotMode = false;
                }
            }
            var middleX = (box[0] + box[2]) / 2;
            var middleY = (box[1] + box[3]) / 2;
            var x = box[0];
            var y = box[1];
            if (Math.max(0, p[0] - middleX)) {
                x = box[2];
            }
            if (Math.max(0, p[1] - middleY)) {
                y = box[3];
            }
            if ((mode - 5) * near(p, x, y, radius)) {
                handle = [box[0] + box[2] - x, box[1] + box[3] - y];
                picked = model.selected;
                mode = 2;
            }
            if ((mode - 5) * near(p, middleX, box[1] - radius * 6 / 7, radius * 3 / 7)) {
                picked = model.selected;
                mode = 3;
            }
        }
        if (!(picked + 1)) {
            picked = candidate(p, radius);
        }
        if (picked + 1) {
            var member = model.selectionIndex(indices, picked);
            if (control) {
                var toggled = indices.slice();
                if (member + 1) {
                    var removed = toggled.splice(member, 1);
                } else {
                    var added = toggled.push(picked);
                }
                model.select(toggled);
            } else {
                if (!(member + 1)) {
                    indices = [picked];
                    model.select(indices);
                }
                if (!(mode - 1)) {
                    var box = model.selectionBounds(indices);
                    center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
                }
                model.edit = [model.shapes[picked], p, mode, center, handle, 0 - 1, 1, indices];
            }
        } else {
            if (!control) {
                indices = [];
                model.select(indices);
            }
            model.marquee = [indices, false];
        }
    };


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


    // EN/RU: Arm the current selection tool / Запустить текущее выделение.
    var begin = function(p, radius, control) {
        model.edit = false;
        model.marquee = false;
        if (!(model.tool - 7)) {
            nodes(p, radius, control);
        } else {
            objects(p, radius, control);
        }
    };
    return [begin, marquee];
};
