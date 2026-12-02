// Copyright (c) 2026 bhgv
// EN: Offset one centerline span by the brush radius.
// RU: Смещать один участок осевой линии на радиус кисти.


// EN: Bind the edge constructor. Convert one span and nib radius into
// its two directed wall candidates and a bounded coverage patch.
// RU: Подключить построение границы. По участку и радиусу кисти вернуть
// две направленные стороны и ограниченную область заливки.
desktopBrushSpan = function(make) {
    // EN: Return the rectangle containing both boxes.
    // RU: Вернуть прямоугольник, содержащий обе рамки.
    var bounds = function(a, b) {
        return [Math.min(a[0], b[0]), Math.min(a[1], b[1]), Math.max(a[2], b[2]), Math.max(a[3], b[3])];
    };


    return function(span, radius) {
        var patch = false;
        var a = false;
        var b = false;
        if (span[0]) {
            var inner = span[3] - radius;
            a = make(1, span[1], span[2], span[3] + radius, span[4], span[5]);
            var box = [span[1], span[2], span[1], span[2]];
            if (Math.max(0, inner)) {
                b = make(1, span[1], span[2], inner, span[4] + span[5], 0 - span[5]);
                box = b[7];
            }
            patch = [1, span[1], span[2], span[3], span[4], span[5], bounds(a[7], box)];
        } else {
            var dx = span[3] - span[1];
            var dy = span[4] - span[2];
            var length = Math.sqrt(dx * dx + dy * dy);
            var nx = radius * dy / length;
            var ny = radius * dx / length;
            a = make(0, span[1] + nx, span[2] - ny, dx, dy, 0);
            b = make(0, span[3] - nx, span[4] + ny, 0 - dx, 0 - dy, 0);
            patch = [0, span[1], span[2], dx / length, dy / length, length, bounds(a[7], b[7])];
        }
        return [a, b, patch];
    };
};
