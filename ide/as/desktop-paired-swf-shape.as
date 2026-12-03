// Copyright (c) 2026 bhgv
// EN: Encode one editable contour or bitmap rectangle as a standard DefineShape3.
// RU: Записывать редактируемый контур или растровый прямоугольник как DefineShape3.


// EN: Return a shape writer borrowing the binary encoders and geometry helpers.
// RU: Вернуть запись фигуры с заимствованными упаковщиками и геометрией.
desktopSWFShape = function(codec, bounds, cubic, makeEdges) {
    var scalar = codec[0];
    var writer = codec[1];
    var widthOf = codec[2];
    var rect = codec[3];
    var matrix = codec[4];

    // EN: Append the packed RGB and opacity channel of a style or stop.
    // RU: Добавить RGB и канал непрозрачности стиля или точки градиента.
    var rgba = function(bytes, color, alpha) {
        var r = Math.floor(color / 65536);
        var g = Math.floor((color - r * 65536) / 256);
        var added = bytes.push(r, g, color - r * 65536 - g * 256, alpha);
    };

    var edges = makeEdges(widthOf, cubic);

    return function(id, art, bitmap) {
        var bytes = [];
        var written = scalar(bytes, id, 2);
        var filled = !!art[2] * 1;
        var stroked = !filled * 1;
        var style = art[9];
        if (style) {
            stroked = !!art[1] * 1;
        }
        var nodes = art[3];
        var box = [];
        if (bitmap) {
            filled = 1;
            stroked = 0;
            style = false;
            var w = art[1];
            var h = art[2];
            box = [0, 0, w, h];
            nodes = [[0, 0, 0], [1, w, 0], [1, w, h], [1, 0, h], [4, 0, 0]];
        } else {
            box = bounds(art);
            if (stroked) {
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
                var alpha = 255;
                if (style) {
                    alpha = Math.round(style[1] * 255 / 100);
                }
                if (!!style * !!(style[3] + 1)) {
                    var type = bytes.push(16);
                    var written = matrix(bytes, [Math.max(1, bounds(art)[2] - bounds(art)[0]) * 20 / 32768,
                        0, 0, 1, (bounds(art)[0] + bounds(art)[2]) / 2, (bounds(art)[1] + bounds(art)[3]) / 2]);
                    var stop = bytes.push(2, 0);
                    var written = rgba(bytes, art[0], alpha);
                    var stop = bytes.push(255);
                    var written = rgba(bytes, style[3], alpha);
                } else {
                    var type = bytes.push(0);
                    var written = rgba(bytes, art[0], alpha);
                }
            }
        }
        var lineCount = bytes.push(stroked);
        if (stroked) {
            var line = art[0];
            var alpha = 255;
            if (style) {
                line = style[0];
                alpha = Math.round(style[2] * 255 / 100);
            }
            var written = scalar(bytes, art[1] * 20, 2);
            var written = rgba(bytes, line, alpha);
        }
        var widths = bytes.push(16 * filled + stroked);
        var encoded = edges(writer(bytes), nodes, filled, stroked);
        return bytes;
    };
};
