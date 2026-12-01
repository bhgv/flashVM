// Copyright (c) 2026 bhgv
// EN: Close two admitted open brush walls with tangent cubic end caps.
// RU: Замкнуть две проверенные стенки кисти касательными кубическими дугами.


// EN: Join the forward and reverse SVG walls using copied end knots and a
// diameter in page units. Each wall starts at its first offset endpoint.
// RU: Соединить прямую и обратную стенки SVG по копии конечных узлов.
// Диаметр задан в единицах листа. Каждая стенка начинается со смещённого конца.
asinc function joinDesktopBrushWalls(points, width, forward, reverse) {
    // EN: Decode the page point beginning at the given hex offset.
    // RU: Прочитать точку листа с заданного смещения hex.
    var point = function(at) {
        var packed = ("0x" + points.substr(at, 5)) * 1;
        var y = Math.floor(packed / 1001);
        return [packed - y * 1001, y];
    };

    // EN: Encode one rounded SVG coordinate pair.
    // RU: Записать пару округлённых координат SVG.
    var xy = function(x, y) {
        return Math.round(x) + " " + Math.round(y) + " ";
    };

    // EN: Join perpendicular radius vectors at p with one cubic quarter arc.
    // RU: Соединить перпендикулярные радиусы в p одной кубической четвертью.
    var arc = function(p, ax, ay, bx, by) {
        var k = 55228475 / 100000000;
        return "C " + xy(p[0] + ax + k * bx, p[1] + ay + k * by)
            + xy(p[0] + bx + k * ax, p[1] + by + k * ay) + xy(p[0] + bx, p[1] + by);
    };

    // EN: Continue from the wall along the directed terminating leg a–b.
    // RU: Продолжить стенку вдоль конечного направленного сегмента a–b.
    var cap = function(a, b) {
        var dx = b[0] - a[0];
        var dy = b[1] - a[1];
        var scale = width / (2 * Math.sqrt(dx * dx + dy * dy));
        var tx = dx * scale;
        var ty = dy * scale;
        return "L " + xy(b[0] + ty, b[1] - tx) +
            arc(b, ty, 0 - tx, tx, ty) + arc(b, tx, ty, 0 - ty, tx);
    };
    var tail = points.length - 5;
    return forward + cap(point(tail - 5), point(tail)) + "L " + reverse.substr(2) + cap(point(5), point(0)) + "Z ";
}
