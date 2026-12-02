// Copyright (c) 2026 bhgv
// EN: Encode one editable contour or bitmap rectangle as a standard DefineShape3.
// RU: Записывать редактируемый контур или растровый прямоугольник как DefineShape3.


// EN: Return a shape writer borrowing the binary encoders and geometry helpers.
// RU: Вернуть запись фигуры с заимствованными упаковщиками и геометрией.
desktopSWFShape = function(codec, bounds, cubic) {
    var scalar = codec[0];
    var writer = codec[1];
    var widthOf = codec[2];
    var rect = codec[3];
    var matrix = codec[4];

    // EN: Append the solid style's RGB and opaque alpha.
    // RU: Добавить RGB и непрозрачный альфа-канал однотонного стиля.
    var rgba = function(bytes, color) {
        var r = Math.floor(color / 65536);
        var g = Math.floor((color - r * 65536) / 256);
        var added = bytes.push(r, g, color - r * 65536 - g * 256, 255);
    };

    // EN: Encode paths in contour order; point and style state stays private.
    // RU: Записывать рёбра по порядку контуров, удерживая текущую точку и стиль.
    var edges = function(put, nodes, filled) {
        var x = 0;
        var y = 0;
        var startX = 0;
        var startY = 0;
        var styled = false;

        // EN: Emit one signed straight edge measured from the current point.
        // RU: Записать прямое ребро со знаковыми смещениями от текущей точки.
        var line = function(endX, endY) {
            var dx = endX - x;
            var dy = endY - y;
            if (!!dx + !!dy) {
                var width = widthOf(dx, dy, 0, 0);
                var saved = put(3, 2);
                var saved = put(width - 2, 4);
                var saved = put(1, 1);
                var saved = put(dx, width);
                var saved = put(dy, width);
            }
            x = endX;
            y = endY;
        };

        // EN: Emit one quadratic edge with deltas relative to point and control.
        // RU: Записать квадратичное ребро со смещениями от точки и управления.
        var curve = function(endX, endY, cx, cy) {
            var a = cx - x;
            var b = cy - y;
            var c = endX - cx;
            var d = endY - cy;
            var width = widthOf(a, b, c, d);
            var saved = put(2, 2);
            var saved = put(width - 2, 4);
            var saved = put(a, width);
            var saved = put(b, width);
            var saved = put(c, width);
            var saved = put(d, width);
            x = endX;
            y = endY;
        };

        var at = 0;
        while (Math.max(0, nodes.length - at)) {
            var node = nodes[at];
            var verb = node[0];
            var endX = 20 * node[1];
            var endY = 20 * node[2];
            if (!verb) {
                if (styled * filled) {
                    var closed = line(startX, startY);
                }
                x = endX;
                y = endY;
                startX = x;
                startY = y;
                var saved = put(1 + !styled * (4 * filled + 8 * !filled), 6);
                var width = widthOf(x, y, 0, 0);
                var saved = put(width, 5);
                var saved = put(x, width);
                var saved = put(y, width);
                if (!styled) {
                    var saved = put(1, 1);
                }
                styled = true;
            }
            if (!(verb - 1)) {
                var saved = line(endX, endY);
            }
            if (!(verb - 2)) {
                var saved = curve(endX, endY, 20 * node[3], 20 * node[4]);
            }
            if (!(verb - 3)) {
                var saved = cubic([x, y], node, curve);
            }
            if (!(verb - 4)) {
                var saved = line(startX, startY);
            }
            at = at + 1;
        }
        if (styled * filled) {
            var closed = line(startX, startY);
        }
        var end = put(0, 6);
    };

    return function(id, art, bitmap) {
        var bytes = [];
        var written = scalar(bytes, id, 2);
        var filled = !!art[2] * 1;
        var nodes = art[3];
        var box = [];
        if (bitmap) {
            filled = 1;
            var w = art[1];
            var h = art[2];
            box = [0, 0, w, h];
            nodes = [[0, 0, 0], [1, w, 0], [1, w, h], [1, 0, h], [4, 0, 0]];
        } else {
            box = bounds(art);
            if (!filled) {
                var padding = art[1] / 2;
                box = [box[0] - padding, box[1] - padding, box[2] + padding, box[3] + padding];
            }
        }
        var written = rect(bytes, box);
        var count = bytes.push(filled);
        if (filled) {
            if (bitmap) {
                var type = bytes.push(65);
                var written = scalar(bytes, bitmap, 2);
                var written = matrix(bytes, [20, 0, 0, 20, 0, 0]);
            } else {
                var type = bytes.push(0);
                var written = rgba(bytes, art[0]);
            }
            var noStroke = bytes.push(0);
        } else {
            var lineCount = bytes.push(1);
            var written = scalar(bytes, art[1] * 20, 2);
            var written = rgba(bytes, art[0]);
        }
        var widths = bytes.push(16 * filled + !filled);
        var encoded = edges(writer(bytes), nodes, filled);
        return bytes;
    };
};
