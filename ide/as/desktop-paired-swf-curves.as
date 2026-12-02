// Copyright (c) 2026 bhgv
// EN: Convert cubic artwork to bounded SWF quadratic segments in twips.
// RU: Преобразовывать кубические кривые в ограниченные квадратичные сегменты SWF.


// EN: Read endpoint and controls in editor order and emit connected quadratics
// to the borrowed edge writer. Subdivide by the cubic's third difference.
// RU: Прочитать конец и управляющие точки и выдать связанные квадратичные дуги.
// Число частей определяется третьей разностью кубической кривой.
desktopSWFCubic = function(start, node, append) {
    var x0 = start[0];
    var y0 = start[1];
    var x1 = 20 * node[3];
    var y1 = 20 * node[4];
    var x2 = 20 * node[5];
    var y2 = 20 * node[6];
    var x3 = 20 * node[1];
    var y3 = 20 * node[2];
    var ax = x3 - 3 * x2 + 3 * x1 - x0;
    var ay = y3 - 3 * y2 + 3 * y1 - y0;
    var bx = 3 * (x2 - 2 * x1 + x0);
    var by = 3 * (y2 - 2 * y1 + y0);
    var cx = 3 * (x1 - x0);
    var cy = 3 * (y1 - y0);
    var count = 1;
    var extent = Math.max(Math.abs(ax), Math.abs(ay));
    while (Math.max(0, extent - 16 * count * count * count)) {
        count = count * 2;
    }
    var step = 1 / count;
    var at = 0;
    while (Math.max(0, count - at)) {
        var t = at * step;
        var end = (at + 1) * step;
        var px = x0 + t * (cx + t * (bx + t * ax));
        var py = y0 + t * (cy + t * (by + t * ay));
        var ex = x0 + end * (cx + end * (bx + end * ax));
        var ey = y0 + end * (cy + end * (by + end * ay));
        var dx = cx + t * (2 * bx + 3 * t * ax);
        var dy = cy + t * (2 * by + 3 * t * ay);
        var ux = cx + end * (2 * bx + 3 * end * ax);
        var uy = cy + end * (2 * by + 3 * end * ay);
        var qx = (px + ex) / 2 + step * (dx - ux) / 4;
        var qy = (py + ey) / 2 + step * (dy - uy) / 4;
        var saved = append(Math.round(ex), Math.round(ey), Math.round(qx), Math.round(qy));
        at = at + 1;
    }
};
