// Copyright (c) 2026 bhgv
// EN: Circle-circle contact calculation for the brush boundaries.
// RU: Вычисление пересечений круговых границ мазка.


// EN: Use the radical axis of a and b to save contacts through the supplied
// cut-list operations. Coincident circles are cut at each other's endpoints.
// RU: Найти контакты a и b по радикальной оси и записать их через операции
// разрезов. Совпадающие окружности разрезаются по концам дуг друг друга.
desktopBrushCircleContact = function(a, b, contact) {
    var cut = contact[0];
    var shared = contact[1];
    var epsilon = 1 / 100000000;
    var dx = b[1] - a[1];
    var dy = b[2] - a[2];
    var distance = Math.sqrt(dx * dx + dy * dy);
    var r = a[3];
    var s = b[3];
    if (Math.max(0, distance - epsilon)) {
        var separation = Math.max(distance - r - s, Math.abs(r - s) - distance);
        if (!Math.max(0, separation - epsilon)) {
            var along = ((r - s) * (r + s) + distance * distance) / (2 * distance);
            var x = a[1] + along * dx / distance;
            var y = a[2] + along * dy / distance;
            var tangent = Math.min(Math.abs(distance - r - s), Math.abs(distance - Math.abs(r - s)));
        var height = Math.sqrt(Math.max(0, (r - along) * (r + along))) / distance;
            height = height * !!Math.max(0, tangent - epsilon);
            var first = cut(a, b, x - height * dy, y + height * dx);
            if (height) {
                var second = cut(a, b, x + height * dy, y - height * dx);
            }
        }
    } else {
        if (!Math.max(0, Math.abs(r - s) - epsilon)) {
            var overlap = shared(a, b);
        }
    }
};
