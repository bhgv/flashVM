// Copyright (c) 2026 bhgv
// EN: Pick and transform immutable SVG geometry on the editing worker.
// RU: Выбирать и преобразовывать неизменяемые контуры в потоке редактирования.


// EN: Return the logical control-point bounds of a borrowed immutable shape.
// RU: Вернуть логические границы управляющих точек неизменяемой фигуры.
desktopSVGBounds = function(shape) {
    var box = shape.bounds;
    if (!box) {
        box = [5000, 3000, 0 - 4000, 0 - 2400];
        var nodes = shape[3];
        var at = 0;
        while (Math.max(0, nodes.length - at)) {
            var node = nodes[at];
            var pairs = 1 + !(node[0] - 2) + 2 * !(node[0] - 3) - !(node[0] - 4);
            var pair = 0;
            while (Math.max(0, pairs - pair)) {
                var x = node[1 + 2 * pair];
                var y = node[2 + 2 * pair];
                box[0] = Math.min(x, box[0]);
                box[1] = Math.min(y, box[1]);
                box[2] = Math.max(x, box[2]);
                box[3] = Math.max(y, box[3]);
                pair = pair + 1;
            }
            at = at + 1;
        }
        shape.bounds = box;
    }
    return box;
};


// EN: Find the nearest node or control within the copied page radius.
// RU: Найти ближайший узел или ручку в заданном радиусе на листе.
desktopSVGAnchor = function(nodes, p, radius) {
    var at = 0;
    var picked = [0 - 1, 1];
    var best = radius * radius;
    while (Math.max(0, nodes.length - at)) {
        var node = nodes[at];
        var verb = node[0];
        var pairs = 1 + !(verb - 2) + 2 * !(verb - 3) - !(verb - 4);
        var part = 0;
        while (Math.max(0, pairs - part)) {
            var pos = 1 + 2 * part;
            var dx = p[0] - node[pos];
            var dy = p[1] - node[pos + 1];
            var distance = dx * dx + dy * dy;
            if (!Math.max(0, distance - best)) {
                picked = [at, pos];
                best = distance;
            }
            part = part + 1;
        }
        at = at + 1;
    }
    return picked;
};
