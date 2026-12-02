// Copyright (c) 2026 bhgv
// EN: Contact calculation for brush boundaries with a straight side.
// RU: Вычисление пересечений границ мазка с прямой стороной.


// EN: Bind cut-list operations. Return line-line and line-circle solvers.
// RU: Подключить запись разрезов. Вернуть пересечение прямых и прямой с дугой.
desktopBrushLineContacts = function(contact) {
    var cut = contact[0];
    var shared = contact[1];
    var epsilon = 1 / 100000000;


    // EN: Intersect two lines, or split their common interval if collinear.
    // RU: Пересечь две прямые или разделить их коллинеарный интервал.
    var lines = function(a, b) {
        var dx = b[1] - a[1];
        var dy = b[2] - a[2];
        var cross = a[3] * b[4] - a[4] * b[3];
        if (Math.max(0, Math.abs(cross) - epsilon)) {
            var t = (dx * b[4] - dy * b[3]) / cross;
            var contact = cut(a, b, a[1] + a[3] * t, a[2] + a[4] * t);
        } else {
            if (!Math.max(0, Math.abs(dx * a[4] - dy * a[3]) - epsilon)) {
                var overlap = shared(a, b);
            }
        }
    };


    // EN: Cut a line and an arc at both roots of the line-circle equation.
    // RU: Разделить отрезок и дугу в обоих корнях уравнения пересечения.
    var lineCircle = function(line, circle) {
        var dx = line[3];
        var dy = line[4];
        var ax = circle[1] - line[1];
        var ay = circle[2] - line[2];
        var length2 = dx * dx + dy * dy;
        var middle = (ax * dx + ay * dy) / length2;
        var cross = ax * dy - ay * dx;
        var height2 = circle[3] * circle[3] - cross * cross / length2;
        if (!Math.max(0, 0 - height2 - epsilon)) {
            var step = Math.sqrt(Math.max(0, height2) / length2) * !!Math.max(0, height2 - epsilon);
            var t = middle - step;
            var first = cut(line, circle, line[1] + dx * t, line[2] + dy * t);
            if (Math.max(0, height2 - epsilon)) {
                t = middle + step;
                var second = cut(line, circle, line[1] + dx * t, line[2] + dy * t);
            }
        }
    };


    return [lines, lineCircle];
};
