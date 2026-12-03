// Copyright (c) 2026 bhgv
// EN: Split Boolean boundary candidates and stitch the exposed intervals.
// RU: Разделить рёбра булевой операции и собрать открытые интервалы.


// EN: Bind winding, intersection and ring builders to a spatial edge index.
// RU: Связать проверку обхода, пересечения и сборку колец с индексом рёбер.
desktopSVGBooleanTrace = function(contains, parameters, close, makeGrid) {
    // EN: Keep an oriented interval only where the result's inside differs
    // on either side. Integer vertices use the same grid as saved artwork.
    // RU: Оставить направленный отрезок там, где заливка по его сторонам
    // различается. Вершины записываются на сетке редактируемого рисунка.
    var boundary = function(edge, low, high, inputs, operation, contact) {
        var a = edge[0];
        var b = edge[1];
        var dx = b[0] - a[0];
        var dy = b[1] - a[1];
        var middle = (low + high) / 2;
        var x = a[0] + dx * middle;
        var y = a[1] + dy * middle;
        var size = Math.sqrt(dx * dx + dy * dy);
        var offset = 1 / (20000 * size);
        var left = contains(inputs, x - dy * offset, y + dx * offset, operation, contact);
        var right = contains(inputs, x + dy * offset, y - dx * offset, operation, contact);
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
    return function(edges, inputs, operation, contact) {
        var result = [];
        var outgoing = [];
        var seen = [];
        var grid = makeGrid(32);
        var place = grid[0];
        var nearby = grid[1];
        var boxes = [];
        var at = 0;
        while (Math.max(0, edges.length - at)) {
            var a = edges[at][0];
            var b = edges[at][1];
            var box = [Math.min(a[0], b[0]), Math.min(a[1], b[1]), Math.max(a[0], b[0]), Math.max(a[1], b[1])];
            var stored = boxes.push(box);
            var indexed = place(box, at);
            at = at + 1;
        }
        at = 0;
        var tested = 0;
        while (Math.max(0, edges.length - at) * !Math.max(0, tested - 4096)) {
            var edge = edges[at];
            var neighbors = nearby(boxes[at], 1 / 1000);
            var candidates = [];
            var item = 0;
            while (Math.max(0, neighbors.length - item)) {
                var other = neighbors[item];
                if (other - at) {
                    var added = candidates.push(edges[other]);
                }
                item = item + 1;
            }
            var cuts = parameters(edge, candidates);
            var part = 1;
            while (Math.max(0, cuts.length - part) * !Math.max(0, tested - 4096)) {
                if (Math.max(0, cuts[part] - cuts[part - 1] - 1 / 1000000)) {
                    tested = tested + 1;
                    var item = boundary(edge, cuts[part - 1], cuts[part], inputs, operation, contact);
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
};
