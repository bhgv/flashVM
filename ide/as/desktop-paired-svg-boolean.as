// Copyright (c) 2026 bhgv
// EN: Apply union, subtraction or intersection to bounded editable contours.
// RU: Выполнять объединение, вычитание и пересечение редактируемых контуров.


// EN: Install a single-transaction Boolean reducer using copied path geometry.
// RU: Подключить булевы операции как одну правку по копиям геометрии контуров.
desktopSVGBoolean = function(model, kernel) {
    var polygons = kernel[0];
    var inside = kernel[1];
    var parameters = kernel[2];
    var close = kernel[3];


    // EN: Evaluate union, bottom-minus-others, or all-input intersection.
    // RU: Проверить принадлежность объединению, разности или пересечению.
    var contains = function(inputs, x, y, operation) {
        var found = 0;
        var first = inside(inputs[0], x, y);
        var at = 1;
        while (Math.max(0, inputs.length - at)) {
            found = found + inside(inputs[at], x, y);
            at = at + 1;
        }
        return !(operation - 0) * !!(first + found) + !(operation - 1) * first * !found +
            !(operation - 2) * !(first + found - inputs.length);
    };


    // EN: Collect sampled edges and close open fills under the SVG fill rule.
    // RU: Собрать отрезки и неявно замкнуть открытые заливки по правилу SVG.
    var append = function(edges, rings) {
        var part = 0;
        while (Math.max(0, rings.length - part) * !Math.max(0, edges.length - 1024)) {
            var points = rings[part][0];
            var a = points[points.length - 1];
            var at = 0;
            while (Math.max(0, points.length - at) * !Math.max(0, edges.length - 1024)) {
                var b = points[at];
                if (Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1])) {
                    var added = edges.push([a, b]);
                }
                a = b;
                at = at + 1;
            }
            part = part + 1;
        }
    };


    // EN: Keep an oriented interval only where the result's inside differs
    // on either side. Integer vertices use the same grid as saved artwork.
    // RU: Оставить направленный отрезок там, где заливка по его сторонам
    // различается. Вершины записываются на сетке редактируемого рисунка.
    var boundary = function(edge, low, high, inputs, operation) {
        var a = edge[0];
        var b = edge[1];
        var dx = b[0] - a[0];
        var dy = b[1] - a[1];
        var middle = (low + high) / 2;
        var x = a[0] + dx * middle;
        var y = a[1] + dy * middle;
        var size = Math.sqrt(dx * dx + dy * dy);
        var offset = 1 / (20000 * size);
        var left = contains(inputs, x - dy * offset, y + dx * offset, operation);
        var right = contains(inputs, x + dy * offset, y - dx * offset, operation);
        var result = false;
        if (left - right) {
            var first = [Math.round(a[0] + dx * low), Math.round(a[1] + dy * low)];
            var last = [Math.round(a[0] + dx * high), Math.round(a[1] + dy * high)];
            if (Math.abs(first[0] - last[0]) + Math.abs(first[1] - last[1])) {
                result = [first, last, false];
                if (right) {
                    result = [last, first, false];
                }
            }
        }
        return result;
    };


    // EN: Split every input at crossings and index surviving output edges.
    // RU: Разделить входные рёбра в пересечениях и собрать выходящие отрезки.
    var trace = function(edges, inputs, operation) {
        var result = [];
        var outgoing = [];
        var seen = [];
        var at = 0;
        var tested = 0;
        while (Math.max(0, edges.length - at) * !Math.max(0, tested - 4096)) {
            var edge = edges[at];
            var cuts = parameters(edge, edges);
            var part = 1;
            while (Math.max(0, cuts.length - part) * !Math.max(0, tested - 4096)) {
                if (Math.max(0, cuts[part] - cuts[part - 1] - 1 / 1000000)) {
                    tested = tested + 1;
                    var item = boundary(edge, cuts[part - 1], cuts[part], inputs, operation);
                    if (item) {
                        var start = item[0].join(",");
                        var name = start + "_" + item[1].join(",");
                        if (!seen[name]) {
                            seen[name] = true;
                            var added = result.push(item);
                            if (!outgoing[start]) {
                                outgoing[start] = [];
                            }
                            var added = outgoing[start].push(item);
                        }
                    }
                }
                part = part + 1;
            }
            at = at + 1;
        }
        var nodes = false;
        if (!Math.max(0, tested - 4096)) {
            nodes = close(result, outgoing);
        }
        return nodes;
    };


    // EN: Preserve the bottom operand's appearance and ID, and publish once.
    // RU: Сохранить оформление и ID нижней фигуры, записав результат одной правкой.
    return function(operation) {
        var indices = model.picked();
        var valid = !!Math.max(0, indices.length - 1);
        var edges = [];
        var inputs = [];
        var list = [];
        var base = false;
        var target = 0;
        var at = 0;
        while (valid * Math.max(0, model.shapes.length - at)) {
            var shape = model.shapes[at];
            if (model.selectionIndex(indices, at) + 1) {
                valid = shape[2] * !shape[7];
                if (valid) {
                    if (!base) {
                        base = shape;
                        target = list.length;
                    }
                    var rings = polygons(shape[3], false);
                    var added = inputs.push(rings);
                    append(edges, rings);
                    valid = !Math.max(0, edges.length - 1024);
                }
            } else {
                var kept = list.push(shape);
            }
            at = at + 1;
        }
        if (valid) {
            var nodes = trace(edges, inputs, operation);
            if (nodes) {
                var selection = [];
                if (nodes.length) {
                    var result = base.slice();
                    result[3] = nodes;
                    result[4] = "";
                    result[5] = 0;
                    var inserted = list.splice(target, 0, result);
                    selection = [target];
                }
                if (model.commit(list)) {
                    model.select(selection);
                }
            } else {
                model.sceneError = "Could not reconstruct the selected boundaries.";
            }
        } else {
            model.sceneError = "Select two or more filled paths within the Boolean geometry budget.";
        }
    };
};
