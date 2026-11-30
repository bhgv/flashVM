// Copyright (c) 2026 bhgv
// EN: Sample the cubic curves of a complete vector payload on an isolated worker.
// RU: Вычислять точки кубических кривых целой векторной записи в отдельном потоке.

// EN: Read a copied payload and return its cubic sample batches in wire order.
// Cubic coordinates use units of 1/4096 page pixel, exact for sixteen equal subdivisions.
// RU: Прочитать копию записи и вернуть порции точек кубических кривых в порядке передачи.
// Координаты кубических кривых заданы в 1/4096 пикселя для точного разбиения на 16 частей.
asinc function prepareDesktopVector(source) {
    // EN: Sample one cubic in exact fixed-point page units.
    // RU: Вычислить точки одной кубической кривой с точной дискретизацией.
    var sample = function(lastX, lastY, cx, cy, cx2, cy2, x, y) {
        var curve = "";
        var t = 1;
        while (Math.max(0, 17 - t)) {
            var v = 16 - t;
            var a = v * v * v;
            var b = 3 * v * v * t;
            var c = 3 * v * t * t;
            var d = t * t * t;
            var px = a * lastX + b * cx + c * cx2 + d * x;
            var py = a * lastY + b * cy + c * cy2 + d * y;
            curve = curve + "," + px + "," + py;
            t = t + 1;
        }
        return curve;
    };
    // EN: Read one unsigned word from the counted hex payload.
    // RU: Прочитать беззнаковое слово из hex-записи известной длины.
    var word = function(data, offset) {
        return ("0x" + data.substr(offset, 8)) * 1;
    };
    var flags = Math.floor(word(source, 0) / 65536);
    var stride = 40 + Math.floor(flags / 2) * 16;
    var at = 48 + (flags - 2 * Math.floor(flags / 2)) * 24;
    var paths = word(source, at);
    at = at + 8;
    var curves = ["curves"];
    var valid = !(!(0 * (flags + paths) + 1) + Math.max(0, flags - 3) + Math.max(0, paths - 33));
    while (paths * valid) {
        var nodes = word(source, at + 24);
        at = at + 32;
        valid = !(!nodes + Math.max(0, nodes - 4096) + Math.max(0, at + nodes * stride - source.length));
        var lastX = 0;
        var lastY = 0;
        while (nodes * valid) {
            var verb = word(source, at);
            var x = word(source, at + 8);
            var y = word(source, at + 16);
            if (!(verb - 4)) {
                var cx = word(source, at + 24);
                var cy = word(source, at + 32);
                var cx2 = word(source, at + 40);
                var cy2 = word(source, at + 48);
                var curve = sample(lastX, lastY, cx, cy, cx2, cy2, x, y);
                var queued = curves.push(curve);
            }
            at = at + stride;
            lastX = x;
            lastY = y;
            nodes = nodes - 1;
        }
        paths = paths - 1;
    }
    var result = "";
    if (valid * !(source.length - at)) {
        result = curves.join("|");
    }
    return result;
}
