// Copyright (c) 2026 bhgv
// EN: Convert brush samples into a bounded centerline on its own system thread.
// RU: Построить ограниченную осевую линию кисти в системном потоке.


// EN: Return a packed subset of page points within one unit of the original
// polyline. Keep both ends and refuse paths beyond the knot budget.
// RU: Вернуть упакованные точки, сохранив концы и точность до единицы листа.
// Слишком сложная линия даёт пустой результат.
asinc function simplifyDesktopBrush(points) {
    var x = [];
    var y = [];
    var offset = 0;
    while (Math.max(0, points.length - offset)) {
        var packed = ("0x" + points.substr(offset, 5)) * 1;
        var row = Math.floor(packed / 1001);
        var rowStored = y.push(row);
        var columnStored = x.push(packed - row * 1001);
        offset = offset + 5;
    }

    // EN: Find the most distant interior sample from a finite chord [first,last].
    // RU: Найти самый далёкий внутренний отсчёт от конечной хорды [first,last].
    var split = function(first, last) {
        var dx = x[last] - x[first];
        var dy = y[last] - y[first];
        var length2 = dx * dx + dy * dy;
        var pivot = 0;
        var limit = 1;
        var i = first + 1;
        while (Math.max(0, last - i)) {
            var px = x[i] - x[first];
            var py = y[i] - y[first];
            var t = Math.min(1, Math.max(0, (px * dx + py * dy) / (length2 + !length2)));
            px = px - t * dx;
            py = py - t * dy;
            var distance = px * px + py * py;
            if (Math.max(0, distance - limit)) {
                limit = distance;
                pivot = i;
            }
            i = i + 1;
        }
        return pivot;
    };
    var retained = [points.substr(0, 5)];
    var pending = [0, x.length - 1];
    var partitions = 0;
    while (pending.length * Math.max(0, 255 - partitions) * Math.max(0, 129 - retained.length)) {
        var last = pending.pop();
        var first = pending.pop();
        var pivot = split(first, last);
        if (pivot) {
            var queued = pending.push(pivot, last, first, pivot);
            partitions = partitions + 1;
        } else {
            var word = points.substr(last * 5, 5);
            if (retained[retained.length - 1].indexOf(word)) {
                var saved = retained.push(word);
            }
        }
    }
    var result = "";
    if (!pending.length * Math.max(0, retained.length - 1) * !Math.max(0, retained.length - 128)) {
        result = retained.join("");
    }
    return result;
}
