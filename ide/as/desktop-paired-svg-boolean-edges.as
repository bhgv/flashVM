// Copyright (c) 2026 bhgv
// EN: Divide sampled boundary edges at crossings and coincident endpoints.
// RU: Делить рёбра контуров в пересечениях и совпадающих концах.


// EN: Return parameters of interior intersections on edge [a,b]. Include
// projected endpoints of coincident edges so shared boundaries split equally.
// RU: Вернуть параметры пересечений внутри ребра [a,b]. Для совпадающих рёбер
// добавить проекции концов, чтобы общая граница делилась одинаково.
desktopSVGEdgeParameters = function(edge, edges) {
    var a = edge[0];
    var b = edge[1];
    var dx = b[0] - a[0];
    var dy = b[1] - a[1];
    var square = dx * dx + dy * dy;
    var values = [0, 1];
    var epsilon = 1 / 1000000;
    var near = epsilon / 10;
    var at = 0;
    while (Math.max(0, edges.length - at)) {
        var c = edges[at][0];
        var d = edges[at][1];
        var sx = d[0] - c[0];
        var sy = d[1] - c[1];
        var ox = c[0] - a[0];
        var oy = c[1] - a[1];
        var area = dx * sy - dy * sx;
        if (Math.max(0, Math.abs(area) - near)) {
            var t = (ox * sy - oy * sx) / area;
            var u = (ox * dy - oy * dx) / area;
            if (Math.max(0, t - epsilon) * Math.max(0, (1 - epsilon) - t) *
                !(Math.max(0, 0 - u - epsilon) + Math.max(0, u - (1 + epsilon)))) {
                var added = values.push(t);
            }
        } else {
            if (square * !Math.max(0, Math.abs(ox * dy - oy * dx) - near)) {
                var t = (ox * dx + oy * dy) / square;
                var u = ((d[0] - a[0]) * dx + (d[1] - a[1]) * dy) / square;
                if (Math.max(0, t - epsilon) * Math.max(0, (1 - epsilon) - t)) {
                    var added = values.push(t);
                }
                if (Math.max(0, u - epsilon) * Math.max(0, (1 - epsilon) - u)) {
                    var added = values.push(u);
                }
            }
        }
        at = at + 1;
    }
    var sorted = values.sort(16);
    return values;
};
