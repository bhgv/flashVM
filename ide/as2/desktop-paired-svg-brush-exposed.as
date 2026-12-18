// Copyright (c) 2026 bhgv
// EN: Classify boundary intervals of a clipped round-nib stroke.
// RU: Определить видимые интервалы границ мазка круглой кисти.


// EN: Bind the edge sampler on the fit thread.
// RU: Подключить вычисление точек в потоке геометрии.
desktopBrushExposed = function(sample) {
    var epsilon = 1 / 50000;
    // EN/RU: Keep the sidedness probe smaller than the vertex snap / Проба меньше допуска стыка.
    var probe = 1 / 40000000;


    // EN: Compare two unrounded points with the stitching tolerance.
    // RU: Сравнить две дробные точки с допуском стыка.
    var same = function(a, b) {
        var distance = Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1]));
        return !Math.max(0, distance - epsilon);
    };


    // EN: Compare a fragment with indexed candidates for its start, retaining
    // one copy of coincident intervals of the same direction.
    // RU: Сравнить интервал с кандидатами по началу. Совпадающие интервалы
    // одного направления сохраняются один раз.
    var distinct = function(fragments, candidates, p, q, middle) {
        var unique = true;
        var count = candidates.length;
        var at = 0;
        while (unique * (count - at)) {
            var prior = fragments[candidates[at]];
            if (same(p, prior[3])) {
                unique = !(same(q, prior[4]) * same(middle, prior[5]));
            }
            at = at + 1;
        }
        return unique;
    };


    // EN: Keep intervals on the clipped union boundary by testing painted(x,y)
    // on either side. Index each surviving interval by its start for assembly.
    // RU: Сохранить интервалы на границе по проверке painted(x,y) с каждой
    // стороны. Индексировать начало каждого интервала для сборки.
    var exposed = function(edges, inkEdges, painted, starts) {
        var insert = starts[0];
        var nearby = starts[1];
        var fragments = [];
        var count = edges.length;
        var i = 0;
        while (count - i) {
            var edge = edges[i];
            var cuts = edge[6];
            var ordered = cuts.sort(16);
            var size = cuts.length;
            var index = 1;
            var low = 0;
            while (size - index) {
                var high = cuts[index];
                if (Math.max(0, high - low - 1 / 10000000)) {
                    var middle = sample(edge, (low + high) / 2);
                    var x = middle[0];
                    var y = middle[1];
                    var nx = probe * middle[3];
                    var ny = probe * middle[2];
                    // EN: A boundary survives only when ink is inside on its left.
                    // RU: На границе заливка остаётся только с левой стороны.
                    var visible = false;
                    if (Math.max(0, inkEdges - i)) {
                        var left = x - nx;
                        var top = y + ny;
                        if (!Math.max(0, Math.abs(left - 500) - 500) *
                            !Math.max(0, Math.abs(top - 300) - 300)) {
                            visible = !painted(x + nx, y - ny);
                        }
                    } else {
                        visible = painted(x - nx, y + ny);
                    }
                    if (visible) {
                        var p = sample(edge, low);
                        var q = sample(edge, high);
                        var box = [p[0], p[1], p[0], p[1]];
                        var candidates = nearby(box, epsilon);
                        if (distinct(fragments, candidates, p, q, middle)) {
                            var indexed = insert(box, fragments.length);
                            var fragment = fragments.push([edge, low, high, p, q, middle]);
                        }
                    }
                    low = high;
                }
                index = index + 1;
            }
            i = i + 1;
        }
        return fragments;
    };


    return exposed;
};
