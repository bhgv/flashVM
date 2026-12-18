// Copyright (c) 2026 bhgv
// EN: Intersect directed segments and circular arcs before SVG rounding.
// RU: Пересечь направленные отрезки и круговые дуги до округления SVG.


// EN: Provide private edge operations to the geometry worker. An edge stores
// its kind, origin/center, (dx,dy)/(radius,start,sweep), cuts and exact bounds.
// RU: Создать операции над границами для потока геометрии. Граница хранит
// вид, начало/центр, (dx,dy)/(радиус,начало,размах), разрезы и рамку.
desktopBrushEdges = function() {
    var turn = 2 * Math.PI;
    var epsilon = 1 / 100000000;


    // EN: Map an angle to positive travel in the given signed direction.
    // RU: Перевести угол в положительное приращение в заданном направлении.
    var phase = function(angle, start, span) {
        var delta = (angle - start) * (1 - 2 * !!Math.max(0, 0 - span));
        return delta - turn * Math.floor((delta + epsilon) / turn);
    };


    // EN: Evaluate a point and its unit tangent at normalized distance t.
    // RU: Вычислить точку и единичную касательную при параметре t.
    var sample = function(edge, t) {
        var x = edge[1] + t * edge[3];
        var y = edge[2] + t * edge[4];
        var tx = edge[3];
        var ty = edge[4];
        var length = 1;
        if (edge[0]) {
            var angle = edge[4] + t * edge[5];
            var cosine = Math.cos(angle);
            var sine = Math.sin(angle);
            var sign = 1 - 2 * !!Math.max(0, 0 - edge[5]);
            x = edge[1] + edge[3] * cosine;
            y = edge[2] + edge[3] * sine;
            tx = (0 - sign) * sine;
            ty = sign * cosine;
        } else {
            length = Math.sqrt(tx * tx + ty * ty);
        }
        return [x, y, tx / length, ty / length];
    };


    // EN: Construct one directed edge, including its endpoint cuts and box.
    // RU: Создать направленную границу с параметрами концов и рамкой.
    var make = function(kind, x, y, a, b, sweep) {
        var edge = [kind, x, y, a, b, sweep, [0, 1], false];
        var start = sample(edge, 0);
        var end = sample(edge, 1);
        var left = Math.min(start[0], end[0]);
        var top = Math.min(start[1], end[1]);
        var right = Math.max(start[0], end[0]);
        var bottom = Math.max(start[1], end[1]);
        if (kind) {
            var span = Math.abs(sweep) + epsilon;
            if (!Math.max(0, phase(0, b, sweep) - span)) {
                right = x + a;
            }
            if (!Math.max(0, phase(Math.PI / 2, b, sweep) - span)) {
                bottom = y + a;
            }
            if (!Math.max(0, phase(Math.PI, b, sweep) - span)) {
                left = x - a;
            }
            if (!Math.max(0, phase(3 * Math.PI / 2, b, sweep) - span)) {
                top = y - a;
            }
        }
        edge[7] = [left, top, right, bottom];
        return edge;
    };


    // EN: Map a point on the edge's supporting line/circle into its interval.
    // RU: Найти параметр точки на опорной прямой или окружности границы.
    var parameter = function(edge, x, y) {
        var dx = x - edge[1];
        var dy = y - edge[2];
        var t = 0;
        if (edge[0]) {
            t = phase(Math.atan2(dy, dx), edge[4], edge[5]) / Math.abs(edge[5]);
        } else {
            var ex = edge[3];
            var ey = edge[4];
            t = (dx * ex + dy * ey) / (ex * ex + ey * ey);
        }
        return t;
    };


    return [make, sample, phase, parameter];
};
