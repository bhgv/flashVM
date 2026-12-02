// Copyright (c) 2026 bhgv
// EN: Classify boundary intervals of a clipped round-nib stroke.
// RU: Определить видимые интервалы границ мазка круглой кисти.


// EN: Bind the edge sampler and union membership tester for the fit thread.
// RU: Подключить вычисление точек и проверку принадлежности в потоке геометрии.
desktopBrushExposed = function(sample, painted) {
    var epsilon = 1 / 50000;
    // EN/RU: Keep the sidedness probe smaller than the vertex snap / Проба меньше допуска стыка.
    var probe = 1 / 40000000;


    // EN: Compare two unrounded points with the stitching tolerance.
    // RU: Сравнить две дробные точки с допуском стыка.
    var same = function(a, b) {
        return !Math.max(0, Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1])) - epsilon);
    };


    // EN: Skip coincident fragments with the same direction and midpoint.
    // RU: Пропустить совпадающие фрагменты с общим направлением и серединой.
    var distinct = function(fragments, p, q, middle) {
        var unique = true;
        var at = 0;
        while (unique * Math.max(0, fragments.length - at)) {
            var prior = fragments[at];
            if (same(p, prior[3])) {
                unique = !(same(q, prior[4]) * same(middle, prior[5]));
            }
            at = at + 1;
        }
        return unique;
    };


    // EN: Keep intervals on the boundary of the clipped union. The probe
    // on the right discards an edge shared by two already-filled patches.
    // RU: Сохранить интервалы на границе объединения. Проба справа
    // отбрасывает общую границу двух участков сплошной заливки.
    var exposed = function(edges, patches, inkEdges, radius) {
        var fragments = [];
        var i = 0;
        while (Math.max(0, edges.length - i) * !Math.max(0, fragments.length - 512)) {
            var edge = edges[i];
            var cuts = edge[6];
            var ordered = cuts.sort(16);
            var index = 1;
            var low = 0;
            while (Math.max(0, cuts.length - index) * !Math.max(0, fragments.length - 512)) {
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
                            visible = !painted(patches, x + nx, y - ny, radius);
                        }
                    } else {
                        visible = painted(patches, x - nx, y + ny, radius);
                    }
                    if (visible) {
                        var p = sample(edge, low);
                        var q = sample(edge, high);
                        if (distinct(fragments, p, q, middle)) {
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
