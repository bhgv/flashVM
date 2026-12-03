// Copyright (c) 2026 bhgv
// EN: Write closed brush rings using editable SVG cubic arcs.
// RU: Записать замкнутые кольца мазка редактируемыми кубическими дугами SVG.


// EN: Bind the geometry worker's edge sampler and return a ring writer.
// RU: Подключить вычисление точек границы и вернуть запись кольца.
desktopBrushRing = function(sample) {
    // EN: Snap one point to the page and pack its coordinates in 20 bits.
    // RU: Округлить точку на листе и упаковать её координаты в 20 бит.
    var xy = function(x, y) {
        return Math.max(0, Math.min(1000, Math.round(x))) + 1001 * Math.max(0, Math.min(600, Math.round(y)));
    };


    // EN: Emit an exposed part of an edge. Round tips and the offset walls
    // share the same tangent-based cubic construction, up to 90° per cubic.
    // RU: Записать видимую часть границы. Концы кисти и стенки дуги
    // превращаются в кубические сегменты с касательными, до 90° каждый.
    var emit = function(nodes, edge, low, span) {
        var high = low + span;
        if (edge[0]) {
            var count = Math.ceil(Math.abs(edge[5] * span) / (Math.PI / 2) - 1 / 10000000);
            var step = span / Math.max(1, count);
            var angle = Math.abs(edge[5] * step) / 4;
            var handle = 4 * edge[3] * Math.sin(angle) / (3 * Math.cos(angle));
            var start = sample(edge, low);
            var from = xy(start[0], start[1]);
            var i = 1;
            while (!Math.max(0, i - count)) {
                var end = sample(edge, low + i * step);
                var to = xy(end[0], end[1]);
                var first = xy(start[0] + handle * start[2], start[1] + handle * start[3]);
                var second = xy(end[0] - handle * end[2], end[1] - handle * end[3]);
                if (!(!(from - to) * !(from - first) * !(from - second))) {
                    var added = nodes.push(3145728 + to, first, second);
                }
                start = end;
                from = to;
                i = i + 1;
            }
        } else {
            var start = sample(edge, low);
            var end = sample(edge, high);
            var to = xy(end[0], end[1]);
            var from = xy(start[0], start[1]);
            if (to - from) {
                var added = nodes.push(1048576 + to);
            }
        }
    };

    // EN: Write numbers in stroke order. Each command packs a verb and an
    // endpoint. A cubic adds two packed controls without a verb.
    // RU: Записать команды по порядку мазка. Команда содержит глагол и
    // конечную точку. У кубической кривой далее идут две ручки без глагола.
    return function(nodes, path) {
        // EN: Start at an edge change so an arc can cross its parameter seam.
        // RU: Начать со смены границы, чтобы дуга могла пройти через начало отсчёта.
        var start = 0;
        var tail = path[path.length - 1][0][8];
        while (Math.max(0, path.length - start - 1) * !(path[start][0][8] - tail)) {
            start = start + 1;
        }
        var ring = path.slice(start).concat(path.slice(0, start));
        var p = ring[0][3];
        var before = nodes.length;
        var move = nodes.push(xy(p[0], p[1]));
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
            var segment = emit(nodes, item[0], item[1], span);
        }
        if (nodes.length - before - 1) {
            var close = nodes.push(4194304);
        } else {
            var collapsed = nodes.pop();
        }
    };
};
