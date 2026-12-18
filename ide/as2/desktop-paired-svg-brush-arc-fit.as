// Copyright (c) 2026 bhgv
// EN: Fit a circular centerline on the brush geometry thread.
// RU: Подогнать круговую осевую линию в потоке геометрии кисти.


// EN: Fit the knots from first to last through both endpoints and the
// strongest interior turn. Return an empty candidate for a corner, noisy
// run or reversal. Adjacent samples must progress on the fitted arc.
// RU: Подогнать узлы от first до last через концы и наиболее удалённую
// от хорды точку. Угол, шум или разворот дают пустой результат.
desktopBrushArcFit = function(knots, first, last, verify, tolerance) {
    var a = knots[first];
    var b = knots[last];
    var dx = b[0] - a[0];
    var dy = b[1] - a[1];
    var length2 = dx * dx + dy * dy;
    var pivot = first;
    var cross = 0;
    var cross2 = 0;
    var i = first + 1;
    while (last - i) {
        var knot = knots[i];
        var side = dx * (knot[1] - a[1]) - dy * (knot[0] - a[0]);
        var side2 = side * side;
        if (Math.max(0, side2 - cross2)) {
            pivot = i;
            cross = side;
            cross2 = side2;
        }
        i = i + 1;
    }
    var arc = false;
    if (Math.max(0, cross2 - length2) * !!length2) {
        var px = knots[pivot][0] - a[0];
        var py = knots[pivot][1] - a[1];
        var pivot2 = px * px + py * py;
        var cx = (length2 * py - pivot2 * dy) / (2 * cross);
        var cy = (dx * pivot2 - px * length2) / (2 * cross);
        var radius = Math.sqrt(cx * cx + cy * cy);
        cx = cx + a[0];
        cy = cy + a[1];
        var direction = 1 - 2 * !!Math.max(0, cross);
        arc = verify(knots, first, last, [cx, cy, radius, direction, tolerance]);
    }
    return arc;
};
