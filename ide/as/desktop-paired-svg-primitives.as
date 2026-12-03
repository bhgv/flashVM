// Copyright (c) 2026 bhgv
// EN: Construct editable primitives from two copied points, in logical page units.
// RU: Строить редактируемые примитивы по двум точкам в единицах страницы.


// EN: Bind shape construction and line chaining to the worker's document.
// RU: Подключить построение фигур и цепочек к документу потока.
desktopSVGPrimitives = function(model) {
    var figure = function(tool, a, b) {
        var left = Math.min(a[0], b[0]);
        var right = Math.max(a[0], b[0]);
        var top = Math.min(a[1], b[1]);
        var bottom = Math.max(a[1], b[1]);
        var path = [[0, left, top], [1, right, top], [1, right, bottom], [1, left, bottom], [4, 0, 0]];
        if (!(tool - 3)) {
            var x = Math.round((left + right) / 2);
            var y = Math.round((top + bottom) / 2);
            var rx = Math.round((right - left) * 55228475 / 200000000);
            var ry = Math.round((bottom - top) * 55228475 / 200000000);
            path = [[0, right, y], [3, x, bottom, right, y + ry, x + rx, bottom],
                [3, left, y, x - rx, bottom, left, y + ry],
                [3, x, top, left, y - ry, x - rx, top],
                [3, right, y, x + rx, top, right, y - ry], [4, 0, 0]];
        }
        if (!(tool - 4)) {
            path = [[0, a[0], a[1]], [1, b[0], b[1]]];
        }
        return [model.color, 1, model.fill * !!(tool - 4), path, "", 0];
    };
    var insert = function(shape) {
        var list = model.shapes.slice();
        var added = list.push(shape);
        return model.commit(list);
    };
    // EN/RU: Finish a separate open figure / Завершить отдельную открытую фигуру.
    var finish = function() {
        model.finishPath();
        var nodes = model.chain;
        model.chain = [];
        if (Math.max(0, nodes.length - 1)) {
            var committed = insert([model.color, 1, 0, nodes, "", 0]);
        }
    };
    var line = function(a, b) {
        var nodes = model.chain.slice();
        if (!nodes.length) {
            var first = nodes.push([0, a[0], a[1]]);
        }
        var begin = nodes[0];
        var closed = Math.max(0, nodes.length - 2) *
            !Math.max(0, Math.abs(begin[1] - b[0]) + Math.abs(begin[2] - b[1]) - 14);
        if (closed) {
            var end = nodes.push([4, 0, 0]);
            var committed = insert([model.color, 1, model.fill, nodes, "", 0]);
            model.chain = [];
        } else {
            var appended = nodes.push([1, b[0], b[1]]);
            model.chain = nodes;
        }
    };
    return [figure, insert, finish, line];
};
