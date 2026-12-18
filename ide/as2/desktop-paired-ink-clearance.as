// Copyright (c) 2026 bhgv
// EN: Check whether the offset walls can remain independent.
// RU: Проверить, могут ли стенки мазка оставаться независимыми.


// EN: Admit copied page points and a diameter for the paired offset workers.
// Nonadjacent centerline segments must be farther apart than the nib diameter.
// Return the closed/open mode as 2/1, or zero for a clipped or crossing sweep.
// RU: Проверить точки и диаметр для воркеров смещения. Несоседние отрезки
// должны быть дальше диаметра кисти. Вернуть 2 для кольца, 1 для открытого
// пути или ноль при обрезке или пересечении.
safeDesktopBrush = function(points, width) {
    var x = [];
    var y = [];
    var at = 0;
    var clipped = 0;
    var radius = Math.ceil(width / 2);
    while (Math.max(0, points.length - at)) {
        var packed = ("0x" + points.substr(at, 5)) * 1;
        var row = Math.floor(packed / 1001);
        var column = packed - row * 1001;
        var readX = x.push(column);
        var readY = y.push(row);
        var margin = Math.min(Math.min(column, 1000 - column), Math.min(row, 600 - row));
        clipped = clipped + Math.max(0, radius - margin);
        at = at + 5;
    }
    var last = x.length - 1;
    var closed = !(Math.abs(x[0] - x[last]) + Math.abs(y[0] - y[last]));
    var valid = !clipped * Math.max(0, last - 2 * closed);

    // EN: Squared distance from sample k to the finite leg starting at i.
    // RU: Квадрат расстояния от точки k до конечного отрезка с началом в i.
    var distance = function(k, i) {
        var dx = x[i + 1] - x[i];
        var dy = y[i + 1] - y[i];
        var ax = x[k] - x[i];
        var ay = y[k] - y[i];
        var t = Math.min(1, Math.max(0, (ax * dx + ay * dy) / (dx * dx + dy * dy)));
        ax = ax - t * dx;
        ay = ay - t * dy;
        return ax * ax + ay * ay;
    };

    // EN: Signed turn of sample k from the supporting line of leg i.
    // RU: Знак поворота точки k от опорной прямой отрезка i.
    var orientation = function(k, i) {
        return (x[i + 1] - x[i]) * (y[k] - y[i]) - (y[i + 1] - y[i]) * (x[k] - x[i]);
    };

    var i = 0;
    while (valid * Math.max(0, last - i)) {
        var j = i + 2;
        var end = last - closed * !i;
        while (valid * Math.max(0, end - j)) {
            var horizontal = Math.max(Math.min(x[j], x[j + 1]) - Math.max(x[i], x[i + 1]),
                Math.min(x[i], x[i + 1]) - Math.max(x[j], x[j + 1]));
            var vertical = Math.max(Math.min(y[j], y[j + 1]) - Math.max(y[i], y[i + 1]),
                Math.min(y[i], y[i + 1]) - Math.max(y[j], y[j + 1]));
            var separation = Math.max(horizontal, vertical);
            if (!Math.max(0, separation - width)) {
                var crossing = Math.max(0, 0 - orientation(j, i) * orientation(j + 1, i)) *
                    Math.max(0, 0 - orientation(i, j) * orientation(i + 1, j));
                var nearest = Math.min(Math.min(distance(j, i), distance(j + 1, i)),
                    Math.min(distance(i, j), distance(i + 1, j)));
                valid = !crossing * Math.max(0, nearest - width * width);
            }
            j = j + 1;
        }
        i = i + 1;
    }
    return !(!valid) * (1 + closed);
};
