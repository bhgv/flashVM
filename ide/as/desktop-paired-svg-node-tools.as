// Copyright (c) 2026 bhgv
// EN: Apply node commands as single immutable changes.
// RU: Применять команды узлов как единые неизменяемые правки.


// EN: Attach the mutation and geometry functions to the model's node commands.
// RU: Подключить функции геометрии и правок к командам узлов модели.
desktopSVGNodes = function(model, mutate, geometry) {
    // EN/RU: Round the midpoint of two coordinates / Округлить середину координат.
    var interpolate = function(a, b) {
        return Math.round((a + b) / 2);
    };
    // EN: Split the span from a to b at its parameter midpoint.
    // RU: Разделить сегмент от a до b пополам по его параметру.
    var split = function(a, b) {
        var verb = b[0];
        var x = interpolate(a[1], b[1]);
        var y = interpolate(a[2], b[2]);
        var first = [1, x, y];
        var second = b;
        if (!(verb - 2) + !(verb - 3)) {
            var ax = interpolate(a[1], b[3]);
            var ay = interpolate(a[2], b[4]);
            var bx = interpolate(b[1], b[3]);
            var by = interpolate(b[2], b[4]);
            first = [2, interpolate(ax, bx), interpolate(ay, by), ax, ay];
            second = [2, b[1], b[2], bx, by];
            if (!(verb - 3)) {
                var mx = interpolate(b[3], b[5]);
                var my = interpolate(b[4], b[6]);
                bx = interpolate(b[1], b[5]);
                by = interpolate(b[2], b[6]);
                var qx = interpolate(ax, mx);
                var qy = interpolate(ay, my);
                var rx = interpolate(mx, bx);
                var ry = interpolate(my, by);
                first = [3, interpolate(qx, rx), interpolate(qy, ry), ax, ay, qx, qy];
                second = [3, b[1], b[2], rx, ry, bx, by];
            }
        }
        return [first, second];
    };
    // EN: Convert the span from a to b to a cubic, sharing existing cubics.
    // RU: Преобразовать сегмент от a до b в кубический, сохранив готовые кубические.
    var cubic = function(a, b) {
        var result = b;
        if (b[0] - 3) {
            var x = a[1];
            var y = a[2];
            var dx = b[1] - x;
            var dy = b[2] - y;
            var first = [Math.round(x + dx / 3), Math.round(y + dy / 3)];
            var last = [Math.round(x + 2 * dx / 3), Math.round(y + 2 * dy / 3)];
            if (!(b[0] - 2)) {
                first = [Math.round((x + 2 * b[3]) / 3), Math.round((y + 2 * b[4]) / 3)];
                last = [Math.round((b[1] + 2 * b[3]) / 3), Math.round((b[2] + 2 * b[4]) / 3)];
            }
            result = [3, b[1], b[2], first[0], first[1], last[0], last[1]];
        }
        return result;
    };
    // EN/RU: Remove the selection from the private list / Удалить выделение из копии списка.
    var erase = function(list) {
        var selected = model.selected;
        var gone = list.splice(selected, 1);
        model.selected = 0 - 1;
        model.node = 0 - 1;
    };
    return function(code) {
        var selected = model.selected;
        if (selected + 1) {
            var list = model.shapes.slice();
            var shape = list[selected];
            var nodes = shape[3].slice();
            var joins = shape[4];
            if (!joins) {
                joins = "";
            }
            var index = model.node;
            var valid = false;
            if (!(code - 25) * (!!(model.tool - 7) + !(index + 1))) {
                erase(list);
                var removed = model.commit(list);
            } else {
                var mode = !!Math.max(0, code - 29);
                var component = model.controlPoint;
                if ((index + 1) * !!nodes[index] * !!(nodes[index][0] - 4) * !shape[7] *
                    !Math.max(0, code - 32) * (!(component - 1) + mode)) {
                    if (mode) {
                        index = index - !(component - 3);
                    }
                    var changed = false;
                    if (!(code - 26)) {
                        var cut = geometry[2];
                        changed = cut(nodes, index, joins);
                    } else {
                        changed = mutate(nodes, index, code, joins, split, cubic, geometry);
                    }
                    valid = changed[0];
                    index = changed[1];
                    joins = changed[2];
                    if (valid) {
                        list[selected] = [shape[0], shape[1], shape[2], changed[3], joins, 0, shape[6]];
                        var applied = model.commit(list);
                        if (applied) {
                            model.node = index;
                            model.controlPoint = 1;
                        }
                    }
                }
            }
        }
    };
};
