// Copyright (c) 2026 bhgv
// EN: Apply node commands as single immutable changes.
// RU: Применять команды узлов как единые неизменяемые правки.


// EN: Attach node operations and single-entry history to the borrowed model.
// RU: Подключить команды узлов и единую запись истории к заимствованной модели.
desktopSVGNodes = function(model, mutate) {
    var interpolate = function(a, b) {
        return Math.round((a + b) / 2);
    };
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
    var cubic = function(a, b) {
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
        return [3, b[1], b[2], first[0], first[1], last[0], last[1]];
    };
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
            var index = model.node;
            var valid = false;
            if (!(code - 25) * (!!(model.tool - 7) + !(index + 1))) {
                erase(list);
                var removed = model.commit(list);
            } else {
                if ((index + 1) * !shape[7]) {
                    var changed = mutate(nodes, index, code, joins);
                    valid = changed[0];
                    index = changed[1];
                    joins = changed[2];
                    if (valid) {
                        list[selected] = [shape[0], shape[1], shape[2], nodes, joins, 0, shape[6]];
                        var applied = model.commit(list);
                        if (applied) {
                            model.node = index;
                        }
                    }
                }
            }
        }
    };
};
