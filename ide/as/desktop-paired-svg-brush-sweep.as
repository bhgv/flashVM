// Copyright (c) 2026 bhgv
// EN: Trace the union swept by a round nib along line and circle spans.
// RU: Проследить объединение следов круглой кисти на отрезках и дугах.


// EN: Bind the contact solvers, coverage and ring assembly on the fit thread.
// RU: Подключить пересечения, проверку заливки и сборку колец в потоке геометрии.
desktopBrushSweep = function(contact, prepare, coverage, exposed, outline, ring, grid) {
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
        var x = Math.max(a[0] - b[2], b[0] - a[2]);
        var y = Math.max(a[1] - b[3], b[1] - a[3]);
        return !Math.max(0, Math.max(x, y) - epsilon);
    };


    // EN: Index the edges, then check contacts once per pair of nearby
    // edges. Every edge keeps its id for ring serialization.
    // RU: Индексировать границы и проверить контакты один раз на соседнюю
    // пару. Номер каждой границы используется при записи колец.
    var split = function(edges, index) {
        var insert = index[0];
        var nearby = index[1];
        var count = edges.length;
        var i = 0;
        while (count - i) {
            var a = edges[i];
            a[8] = i;
            var stored = insert(a[7], i);
            i = i + 1;
        }
        i = 0;
        while (count - i) {
            var a = edges[i];
            var candidates = nearby(a[7], epsilon);
            var size = candidates.length;
            var at = 0;
            while (size - at) {
                var j = candidates[at];
                if (Math.max(0, j - i)) {
                    var b = edges[j];
                    if (overlap(a[7], b[7])) {
                        var contacts = intersect(a, b);
                    }
                }
                at = at + 1;
            }
            i = i + 1;
        }
    };


    // EN: Build the outline for one path and nib diameter. Return an empty
    // outline to the caller if the directed boundary cannot be closed.
    // RU: Собрать контур пути с заданным диаметром кисти. Вернуть пустой
    // результат, если направленная граница не замыкается.
    return function(path, width) {
        var radius = width / 2;
        var source = prepare(path, radius);
        var cellSize = Math.max(24, width * 2);
        var contacts = split(source[0], grid(cellSize));
        var painted = coverage(source[1], radius, grid(cellSize));
        var starts = grid(4);
        var fragments = exposed(source[0], source[2], painted, starts);
        return outline(fragments, ring, starts[1]);
    };
};
