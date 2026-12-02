// Copyright (c) 2026 bhgv
// EN: Write closed brush rings using editable SVG cubic arcs.
// RU: Записать замкнутые кольца мазка редактируемыми кубическими дугами SVG.


// EN: Bind the geometry worker's edge sampler and return a ring writer.
// RU: Подключить вычисление точек границы и вернуть запись кольца.
desktopBrushRing = function(sample) {
    // EN: Encode one point within the integer SVG page.
    // RU: Записать точку в целых координатах листа SVG.
    var xy = function(x, y) {
        return Math.max(0, Math.min(1000, Math.round(x))) + " " +
            Math.max(0, Math.min(600, Math.round(y))) + " ";
    };


    // EN: Emit an exposed part of an edge. Round tips and the offset walls
    // share the same tangent-based cubic construction, up to 90° per cubic.
    // RU: Записать видимую часть границы. Концы кисти и стенки дуги
    // превращаются в кубические сегменты с касательными, до 90° каждый.
    var emit = function(words, edge, low, span) {
        var high = low + span;
        if (edge[0]) {
            var count = Math.ceil(Math.abs(edge[5] * span) / (Math.PI / 2) - 1 / 10000000);
            var step = span / Math.max(1, count);
            var angle = Math.abs(edge[5] * step) / 4;
            var handle = 4 * edge[3] * Math.sin(angle) / (3 * Math.cos(angle));
            var start = sample(edge, low);
            var i = 1;
            while (!Math.max(0, i - count)) {
                var end = sample(edge, low + i * step);
                var from = xy(start[0], start[1]);
                var to = xy(end[0], end[1]);
                var first = xy(start[0] + handle * start[2], start[1] + handle * start[3]);
                var second = xy(end[0] - handle * end[2], end[1] - handle * end[3]);
                var anchor = " " + from;
                if (anchor.indexOf(" " + to) + anchor.indexOf(" " + first) + anchor.indexOf(" " + second)) {
                    var added = words.push("C " + first + second + to);
                }
                start = end;
                i = i + 1;
            }
        } else {
            var start = sample(edge, low);
            var end = sample(edge, high);
            var to = xy(end[0], end[1]);
            if ((" " + to).indexOf(" " + xy(start[0], start[1]))) {
                var added = words.push("L " + to);
            }
        }
    };

    // EN: Write a directed, closed path into the caller's command list.
    // RU: Записать замкнутый направленный путь в список команд вызывающего.
    return function(words, path) {
        // EN: Start at an edge change so an arc can cross its parameter seam.
        // RU: Начать со смены границы, чтобы дуга могла пройти через начало отсчёта.
        var start = 0;
        var tail = path[path.length - 1][0][8];
        while (Math.max(0, path.length - start - 1) * !(path[start][0][8] - tail)) {
            start = start + 1;
        }
        var ring = path.slice(start).concat(path.slice(0, start));
        var p = ring[0][3];
        var before = words.length;
        var move = words.push("M " + xy(p[0], p[1]));
        var at = 0;
        while (Math.max(0, path.length - at)) {
            var item = ring[at];
            var span = item[2] - item[1];
            at = at + 1;
            var next = ring[Math.min(ring.length - 1, at)];
            while (Math.max(0, ring.length - at) * !(item[0][8] - next[0][8])) {
                span = span + next[2] - next[1];
                at = at + 1;
                next = ring[Math.min(ring.length - 1, at)];
            }
            var segment = emit(words, item[0], item[1], span);
        }
        if (words.length - before - 1) {
            var close = words.push("Z ");
        } else {
            var collapsed = words.pop();
        }
    };
};
