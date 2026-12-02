// Copyright (c) 2026 bhgv
// EN: Validate a candidate centerline arc against the gesture samples.
// RU: Проверить дугу осевой линии по точкам жеста.


// EN: Check [cx,cy,radius,direction,tolerance]. Return an increasing angular
// interval if samples advance along the curve within the page-unit tolerance.
// RU: Проверить [cx,cy,радиус,направление,допуск]. При проходе по дуге
// с отклонением в пределах допуска вернуть возрастающий интервал углов.
desktopBrushArcCheck = function(knots, first, last, circle) {
    var quarter = Math.PI / 2;
    var a = knots[first];
    var cx = circle[0];
    var cy = circle[1];
    var radius = circle[2];
    var arc = false;
    var angle = Math.atan2(a[1] - cy, a[0] - cx);
    var direction = circle[3];
    var sweep = 0;
    // EN: Three knots can support a gentle bend, but a sharp turn needs more evidence.
    // RU: Три узла задают пологую дугу. Для сильного поворота нужно больше точек.
    var limit = quarter * (4 - !(last - first - 2)) / 3;
    var valid = true;
    var i = first + 1;
    while (valid * !Math.max(0, i - last)) {
        var vx = knots[i][0] - cx;
        var vy = knots[i][1] - cy;
        var next = Math.atan2(vy, vx);
        var turn = direction * (next - angle);
        turn = turn - 2 * Math.PI * Math.round(turn / (2 * Math.PI));
        sweep = sweep + turn;
        valid = Math.max(0, turn) * !Math.max(0, turn - quarter * 2 / 3) *
            !Math.max(0, sweep - limit) *
            !Math.max(0, Math.abs(Math.sqrt(vx * vx + vy * vy) - radius) - circle[4]);
        angle = next;
        i = i + 1;
    }
    if (valid) {
        var start = Math.atan2(a[1] - cy, a[0] - cx) - sweep * !!Math.max(0, 0 - direction);
        arc = [1, cx, cy, radius, start, sweep];
    }
    return arc;
};
