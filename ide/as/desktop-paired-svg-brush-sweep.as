// Copyright (c) 2026 bhgv
// EN: Trace the union swept by a round nib along line and circle spans.
// RU: Проследить объединение следов круглой кисти на отрезках и дугах.


// EN: Bind private edge operations and the ring writer on the fit thread.
// RU: Подключить операции над границами и сборку колец в потоке геометрии.
desktopBrushSweep = function(contact, prepare, exposed, outline, ring) {
    var epsilon = 1 / 50000;
    var lines = contact[0];
    var lineCircle = contact[1];
    var circles = contact[2];
    var cut = contact[3];


    // EN: Dispatch a boundary pair by its two supporting geometries.
    // RU: Передать пару границ решателю по видам её опор.
    var intersect = function(a, b) {
        var kind = a[0] + b[0];
        if (kind) {
            if (kind - 1) {
                var curved = circles(a, b, cut);
            } else {
                if (a[0]) {
                    var mixed = lineCircle(b, a);
                } else {
                    var mixed = lineCircle(a, b);
                }
            }
        } else {
            var straight = lines(a, b);
        }
    };


    // EN: Test whether two edge bounds meet, allowing for floating contacts.
    // RU: Проверить пересечение рамок с запасом на погрешность вычислений.
    var overlap = function(a, b) {
        var horizontal = Math.max(a[0] - b[2], b[0] - a[2]);
        var vertical = Math.max(a[1] - b[3], b[1] - a[3]);
        return !Math.max(0, Math.max(horizontal, vertical) - epsilon);
    };


    // EN: Split every pair of candidate edges whose boxes can touch.
    // RU: Разделить каждую пару границ, рамки которых могут соприкоснуться.
    var split = function(edges) {
        var i = 0;
        while (Math.max(0, edges.length - i)) {
            var a = edges[i];
            a[8] = i;
            var j = i + 1;
            while (Math.max(0, edges.length - j)) {
                var b = edges[j];
                if (overlap(a[7], b[7])) {
                    var contacts = intersect(a, b);
                }
                j = j + 1;
            }
            i = i + 1;
        }
    };


    // EN: Build the outline of one stroke on the fit thread. Leave the caller
    // its bounded vector fallback if the arrangement is too large or open.
    // RU: Собрать контур мазка в рабочем потоке. Для слишком большого или
    // незамыкающегося контура вызывающий сохраняет ограниченный векторный путь.
    return function(path, width) {
        var outlineText = "";
        if (!Math.max(0, path[0].length - 64)) {
            var radius = width / 2;
            var source = prepare(path, radius);
            var contacts = split(source[0]);
            var fragments = exposed(source[0], source[1], source[2], radius);
            if (!Math.max(0, fragments.length - 512)) {
                outlineText = outline(fragments, ring);
            }
        }
        return outlineText;
    };
};
