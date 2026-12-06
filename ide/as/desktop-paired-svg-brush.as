// Copyright (c) 2026 bhgv
// EN: Admit a fitted outline or construct circular-nib geometry directly.
// RU: Принять готовый контур или построить геометрию круглой кисти напрямую.


// EN: Append one bounded round sweep from a to b to the given node buffer.
// RU: Добавить ограниченный проход круглой кисти от a до b в буфер узлов.
desktopSVGCapsule = function(nodes, a, b, radius) {
    var bounded = function(v, low, high) {
        return Math.max(low, Math.min(high, Math.round(v)));
    };
    var bend = function(x, y, ax, ay, bx, by) {
        var k = 55228475 / 100000000;
        return [3, bounded(x + bx, 0 - 4000, 5000), bounded(y + by, 0 - 2400, 3000),
            bounded(x + ax + k * bx, 0 - 4000, 5000), bounded(y + ay + k * by, 0 - 2400, 3000),
            bounded(x + bx + k * ax, 0 - 4000, 5000), bounded(y + by + k * ay, 0 - 2400, 3000)];
    };
    var dx = b[0] - a[0];
    var dy = b[1] - a[1];
    var distance = Math.sqrt(dx * dx + dy * dy);
    var tx = radius * dx / Math.max(1, distance) + radius * !distance;
    var ty = radius * dy / Math.max(1, distance);
    var x = a[0];
    var y = a[1];
    var r = b[0];
    var s = b[1];
    var moved = nodes.push([0, bounded(x + ty, 0 - 4000, 5000), bounded(y - tx, 0 - 2400, 3000)]);
    if (distance) {
        var top = nodes.push([1, bounded(r + ty, 0 - 4000, 5000), bounded(s - tx, 0 - 2400, 3000)]);
    }
    var end = nodes.push(bend(r, s, ty, 0 - tx, tx, ty), bend(r, s, tx, ty, 0 - ty, tx));
    if (distance) {
        var bottom = nodes.push([1, bounded(x - ty, 0 - 4000, 5000), bounded(y + tx, 0 - 2400, 3000)]);
    }
    var start = nodes.push(bend(x, y, 0 - ty, tx, 0 - tx, 0 - ty),
        bend(x, y, 0 - tx, 0 - ty, ty, 0 - tx), [4, 0, 0]);
};
