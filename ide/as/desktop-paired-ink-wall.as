// Copyright (c) 2026 bhgv
// EN: Trace one side of the cylindrical sweep on a detached system thread.
// RU: Построить одну сторону прохода круглой кисти в отдельном потоке.


// EN: Read copied page points, nib diameter, traversal direction ±1 and the
// closed flag. Return one SVG wall, or an empty
// string if a sharp inside join would collide with either adjacent join.
// RU: Прочитать копию точек, диаметр, направление ±1 и флаг кольца.
// Вернуть одну стенку SVG или пустую строку, если
// внутренний стык задевает соседний стык.
asinc function traceDesktopBrush(points, width, step, closed) {
    var radius = width / 2;
    var commands = [];
    var valid = true;
    var first = true;
    var last = points.length / 5 - 1;
    var start = last * Math.max(0, 0 - step);
    var finish = last - start;

    // EN: Decode the page coordinates of the indexed knot.
    // RU: Прочитать координаты узла с заданным индексом.
    var point = function(index) {
        var packed = ("0x" + points.substr(index * 5, 5)) * 1;
        var y = Math.floor(packed / 1001);
        return [packed - y * 1001, y];
    };

    // EN: Return the unit tangent and length of the directed leg a–b.
    // RU: Вернуть касательную и длину направленного сегмента a–b.
    var leg = function(a, b) {
        var dx = b[0] - a[0];
        var dy = b[1] - a[1];
        var length = Math.sqrt(dx * dx + dy * dy);
        return [dx / length, dy / length, length];
    };

    // EN: Serialize a rounded point in integer SVG page units.
    // RU: Записать округлённую точку в целых единицах листа SVG.
    var xy = function(x, y) {
        return Math.round(x) + " " + Math.round(y) + " ";
    };

    // EN: Join adjacent legs at p. The exterior keeps tangent cubic handles.
    // The interior meets at the offset intersection, at most half a leg away.
    // RU: Соединить соседние сегменты в p. Снаружи построить кубические ручки,
    // внутри пересечь смещения не дальше половины соседнего сегмента.
    var join = function(p, before, after, verb) {
        var cosine = before[0] * after[0] + before[1] * after[1];
        var cross = before[0] * after[1] - before[1] * after[0];
        var slack = 1 + cosine;
        var acceptable = Math.max(0, slack - 1 / 5);
        var nx = radius * before[1];
        var ny = (0 - radius) * before[0];
        var mx = radius * after[1];
        var my = (0 - radius) * after[0];
        if (acceptable) {
            if (Math.max(0, cross)) {
                var ax = p[0] + nx;
                var ay = p[1] + ny;
                var bx = p[0] + mx;
                var by = p[1] + my;
                var half = Math.sqrt(slack / 2);
                var handle = 2 * radius * cross / (3 * half * (1 + half));
                var outer = commands.push(verb + xy(ax, ay) + "C " +
                    xy(ax + handle * before[0], ay + handle * before[1]) +
                    xy(bx - handle * after[0], by - handle * after[1]) + xy(bx, by));
            } else {
                var trim = (0 - radius) * cross / slack;
                acceptable = Math.max(0, Math.min(before[2], after[2]) - 2 * trim);
                var inner = commands.push(verb + xy(p[0] + (nx + mx) / slack, p[1] + (ny + my) / slack));
            }
        }
        return acceptable;
    };

    var p = point(start);
    var tangent = leg(p, point(start + step));
    var i = start + step;
    if (closed) {
        var incoming = leg(point(finish - step), p);
        valid = join(p, incoming, tangent, "M ");
    } else {
        var begin = commands.push("M " + xy(p[0] + radius * tangent[1], p[1] - radius * tangent[0]));
    }
    while (valid * (finish - i)) {
        p = point(i);
        var next = leg(p, point(i + step));
        valid = join(p, tangent, next, "L ");
        tangent = next;
        i = i + step;
    }
    if (closed) {
        var end = commands.push("Z ");
    }
    var result = "";
    if (valid) {
        result = commands.join("");
    }
    return result;
}
