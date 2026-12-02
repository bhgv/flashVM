// Copyright (c) 2026 bhgv
// EN: Recover circular spans from the sampled brush centerline.
// RU: Восстановить круговые дуги по точкам осевой линии кисти.


// EN: Use fit/check with the captured page-unit tolerance to turn packed
// page knots into a list of line or circle spans and their
// shared nib centers. A circle span has an increasing angle, regardless of
// the direction the pointer travelled. All coordinates still use doubles.
// RU: Подогнать и проверить узлы с допуском в единицах листа. Вернуть
// отрезки или круговые дуги и центры кисти на стыках. Угол дуги возрастает
// независимо от направления жеста. Координаты дробные.
desktopBrushArcs = function(points, fit, check, tolerance) {
    var knots = [];
    var at = 0;
    while (Math.max(0, points.length - at)) {
        var packed = ("0x" + points.substr(at, 5)) * 1;
        var y = Math.floor(packed / 1001);
        var saved = knots.push([packed - y * 1001, y]);
        at = at + 5;
    }


    var spans = [];
    var centers = [knots[0]];
    var curved = false;
    var count = knots.length;
    var end = Math.max(0, count - 1);
    var first = 0;
    while (end - first) {
        var last = first + 1;
        var segment = [0, knots[first][0], knots[first][1], knots[last][0], knots[last][1]];
        var next = first + 2;
        // EN/RU: Stop after passing four unfitted knots / Прервать после четырёх неподогнанных узлов.
        while ((count - next) * (last + 5 - next)) {
            var fitted = fit(knots, first, next, check, tolerance);
            if (fitted) {
                segment = fitted;
                last = next;
                curved = true;
            }
            next = next + 1;
        }
        var span = spans.push(segment);
        var center = centers.push(knots[last]);
        first = last;
    }
    return [spans, centers, curved];
};
