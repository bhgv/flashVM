// Copyright (c) 2026 bhgv
// EN: Index nonhorizontal edges for repeated Boolean winding tests.
// RU: Индексировать негоризонтальные рёбра для повторных булевых проверок обхода.


// EN: Build a borrowed fill test from sampled rings. Buckets contain only
// edges spanning that Y band. The returned test uses nonzero winding.
// RU: Построить проверку заливки по точкам подконтуров. В корзине лежат лишь
// рёбра, проходящие через её полосу Y. Используется ненулевой обход.
desktopSVGBooleanCoverage = function(rings) {
    var height = 16;
    var bands = [];
    var part = 0;
    while (Math.max(0, rings.length - part)) {
        var points = rings[part][0];
        var a = points[points.length - 1];
        var at = 0;
        while (Math.max(0, points.length - at)) {
            var b = points[at];
            var dy = b[1] - a[1];
            if (dy) {
                var low = Math.min(a[1], b[1]);
                var high = Math.max(a[1], b[1]);
                var edge = [low, high, a[0], a[1], (b[0] - a[0]) / dy, 2 * !!Math.max(0, dy) - 1];
                var band = Math.floor(low / height);
                var last = Math.floor(high / height);
                while (Math.max(0, last + 1 - band)) {
                    var entries = bands[band];
                    if (!entries) {
                        entries = [];
                        bands[band] = entries;
                    }
                    var stored = entries.push(edge);
                    band = band + 1;
                }
            }
            a = b;
            at = at + 1;
        }
        part = part + 1;
    }
    return function(x, y) {
        var edges = bands[Math.floor(y / height)];
        var at = 0;
        var winding = 0;
        if (edges) {
            while (Math.max(0, edges.length - at)) {
                var edge = edges[at];
                if (!Math.max(0, edge[0] - y) * Math.max(0, edge[1] - y) *
                    Math.max(0, edge[2] + (y - edge[3]) * edge[4] - x)) {
                    winding = winding + edge[5];
                }
                at = at + 1;
            }
        }
        return !!winding;
    };
};
