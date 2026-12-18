// Copyright (c) 2026 bhgv
// EN: Describe a brush stroke as the union of simple bounded regions.
// RU: Описать мазок как объединение простых ограниченных областей.


// EN: Bind the edge constructor and angle function on the fit thread.
// Return the region builder.
// RU: Подключить построение границ и построение полос в потоке геометрии.
// Вернуть построение области.
desktopBrushRegion = function(make, strokeSpan) {
    var turn = 2 * Math.PI;


    // EN: Prepare floating strip, sector and disk bounds. The rectangular
    // page contributes its four directed sides only when they can clip ink.
    // RU: Подготовить дробные границы полос, секторов и дисков. Стороны листа
    // добавляются только тогда, когда лист может отсечь заливку.
    var prepare = function(path, radius) {
        var spans = path[0];
        var edges = [];
        var patches = [];
        var at = 0;
        var clipped = false;
        while (Math.max(0, spans.length - at)) {
            var span = spans[at];
            var geometry = strokeSpan(span, radius);
            var a = geometry[0];
            var b = geometry[1];
            var patch = geometry[2];
            var first = edges.push(a);
            if (b) {
                var second = edges.push(b);
            }
            var patchBox = patch[6];
            var near = 0 - Math.min(patchBox[0], patchBox[1]);
            var far = Math.max(patchBox[2] - 1000, patchBox[3] - 600);
            clipped = !!(clipped + Math.max(0, Math.max(near, far)));
            var added = patches.push(patch);
            at = at + 1;
        }
        var centers = path[1];
        var seen = [];
        at = 0;
        while (Math.max(0, centers.length - at)) {
            var center = centers[at];
            var x = center[0];
            var y = center[1];
            var key = "p" + (x + 1001 * y);
            if (!seen[key]) {
                seen[key] = true;
                var circle = make(1, x, y, radius, 0, turn);
                var added = edges.push(circle);
                var disk = patches.push([2, x, y, 0, 0, 0, circle[7]]);
                var margin = Math.min(Math.min(x, 1000 - x), Math.min(y, 600 - y));
                clipped = !!(clipped + Math.max(0, radius - margin));
            }
            at = at + 1;
        }
        var inkEdges = edges.length;
        if (clipped) {
            var page = edges.push(make(0, 0, 0, 1000, 0, 0), make(0, 1000, 0, 0, 600, 0),
                make(0, 1000, 600, 0 - 1000, 0, 0), make(0, 0, 600, 0, 0 - 600, 0));
        }
        return [edges, patches, inkEdges];
    };


    return prepare;
};
