// Copyright (c) 2026 bhgv
// EN: Sample editable SVG paths for geometric tests on the document worker.
// RU: Вычислять точки контуров для геометрических проверок в потоке документа.


// EN: Return sampled rings and their closure flags for nodes and an optional
// affine matrix. Subdivision follows curvature in the transformed coordinates.
// RU: Вернуть точки подконтуров и признаки замыкания с учётом матрицы.
// Число отрезков зависит от кривизны в преобразованных координатах.
desktopSVGPolygons = function(nodes, matrix) {
    // EN/RU: Map a single point / Преобразовать одну точку.
    var point = function(x, y) {
        var result = [x, y];
        if (matrix) {
            result = [matrix[0] * x + matrix[2] * y + matrix[4], matrix[1] * x + matrix[3] * y + matrix[5]];
        }
        return result;
    };

    // EN: Append interior points based on the chord error of a borrowed span.
    // RU: Добавить промежуточные точки по отклонению сегмента от хорды.
    var appendCurve = function(ring, previous, node, end) {
        var verb = node[0];
        var first = point(node[3], node[4]);
        var second = first;
        if (!(verb - 3)) {
            second = point(node[5], node[6]);
        }
        var x = previous[0];
        var y = previous[1];
        var bend = Math.max(Math.max(Math.abs(x - 2 * first[0] + second[0]),
            Math.abs(y - 2 * first[1] + second[1])), Math.max(Math.abs(first[0] - 2 * second[0] + end[0]),
            Math.abs(first[1] - 2 * second[1] + end[1])));
        if (!(verb - 2)) {
            bend = Math.max(Math.abs(x - 2 * first[0] + end[0]), Math.abs(y - 2 * first[1] + end[1]));
        }
        var steps = Math.max(1, Math.min(96, Math.ceil(Math.sqrt(2 * bend))));
        var step = 1;
        while (Math.max(0, steps - step)) {
            var t = step / steps;
            var s = 1 - t;
            var px = s * s * x + 2 * s * t * first[0] + t * t * end[0];
            var py = s * s * y + 2 * s * t * first[1] + t * t * end[1];
            if (!(verb - 3)) {
                px = s * s * s * x + 3 * s * s * t * first[0] + 3 * s * t * t * second[0] + t * t * t * end[0];
                py = s * s * s * y + 3 * s * s * t * first[1] + 3 * s * t * t * second[1] + t * t * t * end[1];
            }
            var added = ring.push([px, py]);
            step = step + 1;
        }
    };
    var rings = [];
    var ring = [];
    var previous = [0, 0];
    var at = 0;
    while (Math.max(0, nodes.length - at)) {
        var node = nodes[at];
        var verb = node[0];
        var end = point(node[1], node[2]);
        if (!verb) {
            if (ring.length) {
                var added = rings.push([ring, false]);
            }
            ring = [end];
        } else {
            if (!(verb - 4)) {
                var added = rings.push([ring, true]);
                ring = [];
            } else {
                if (!(verb - 2) + !(verb - 3)) {
                    appendCurve(ring, previous, node, end);
                }
                var added = ring.push(end);
            }
        }
        previous = end;
        at = at + 1;
    }
    if (ring.length) {
        var added = rings.push([ring, false]);
    }
    return rings;
};


// EN: Evaluate nonzero fill winding of borrowed rings, including implicit
// closing edges. Intersections use a half-open vertical interval at vertices.
// RU: Проверить заливку по правилу ненулевого обхода с неявным замыканием.
// Пересечения у вершин используют полуоткрытый интервал по вертикали.
desktopSVGInside = function(rings, x, y) {
    var winding = 0;
    var part = 0;
    while (Math.max(0, rings.length - part)) {
        var points = rings[part][0];
        var a = points[points.length - 1];
        var at = 0;
        while (Math.max(0, points.length - at)) {
            var b = points[at];
            var up = !!Math.max(0, a[1] - y);
            var down = !!Math.max(0, b[1] - y);
            if (up - down) {
                if (Math.max(0, a[0] + (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) - x)) {
                    winding = winding + down - up;
                }
            }
            a = b;
            at = at + 1;
        }
        part = part + 1;
    }
    return !!winding;
};


// EN: Return whether the cursor reaches a painted fill or comes within the
// stroke radius. Open strokes omit the implicit closing edge.
// RU: Проверить попадание в заливку или близость к обводке. Открытая
// обводка не учитывает неявную замыкающую сторону заливки.
desktopSVGContourHit = function(rings, point, filled, radius, inside) {
    var x = point[0];
    var y = point[1];
    var hit = filled * inside(rings, x, y);
    var part = 0;
    while (!hit * Math.max(0, rings.length - part)) {
        var points = rings[part][0];
        var at = 0;
        var a = points[points.length - 1];
        if (!rings[part][1]) {
            a = points[0];
            at = 1;
        }
        while (!hit * Math.max(0, points.length - at)) {
            var b = points[at];
            var dx = b[0] - a[0];
            var dy = b[1] - a[1];
            var size = dx * dx + dy * dy;
            var t = 0;
            if (size) {
                t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / size));
            }
            var ox = x - a[0] - t * dx;
            var oy = y - a[1] - t * dy;
            hit = !Math.max(0, ox * ox + oy * oy - radius * radius);
            a = b;
            at = at + 1;
        }
        part = part + 1;
    }
    return !!hit;
};
