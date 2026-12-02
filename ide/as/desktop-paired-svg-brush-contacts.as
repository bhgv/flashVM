// Copyright (c) 2026 bhgv
// EN: Calculate exact line and circle contacts in the swept brush boundary.
// RU: Вычислить пересечения прямых и окружностей границы мазка.


// EN: Bind the geometry worker's sampling and parameter functions.
// Return a function that records all contacts in two edge cut lists.
// RU: Подключить функции оценки и параметризации границ.
// Вернуть функцию записи контактов в списки обеих границ.
desktopBrushContacts = function(ops) {
    var sample = ops[1];
    var parameter = ops[3];
    var epsilon = 1 / 100000000;


    // EN: Register a common point only if it lies on both finite intervals.
    // RU: Зарегистрировать общую точку только внутри обеих конечных границ.
    var cut = function(a, b, x, y) {
        var s = parameter(a, x, y);
        var t = parameter(b, x, y);
        if (!Math.max(0, 0 - Math.min(s, t) - epsilon) * !Math.max(0, Math.max(s, t) - 1 - epsilon)) {
            var first = a[6].push(Math.min(1, Math.max(0, s)));
            var second = b[6].push(Math.min(1, Math.max(0, t)));
        }
    };


    // EN: Cut coincident finite supports at an endpoint of either interval.
    // RU: Разделить совпадающие опоры в концах обоих конечных интервалов.
    var shared = function(a, b) {
        var p = sample(a, 0);
        var q = sample(a, 1);
        var r = sample(b, 0);
        var s = sample(b, 1);
        var first = cut(a, b, p[0], p[1]);
        var second = cut(a, b, q[0], q[1]);
        var third = cut(a, b, r[0], r[1]);
        var fourth = cut(a, b, s[0], s[1]);
    };


    return [cut, shared];
};
