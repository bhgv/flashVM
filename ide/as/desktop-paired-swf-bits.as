// Copyright (c) 2026 bhgv
// EN: Pack SWF's byte-aligned scalars and signed, most-significant-bit fields.
// RU: Упаковывать числа SWF и знаковые поля от старшего бита к младшему.


// EN: Create private encoders for a single movie export.
// RU: Создать частные упаковщики для одного экспорта ролика.
desktopSWFBits = function() {
    // EN: Append the little-endian low bytes of a nonnegative integer.
    // RU: Записать младшие байты неотрицательного числа.
    var scalar = function(bytes, value, count) {
        while (count) {
            var written = bytes.push(value & 255);
            value = value >>> 8;
            count = count - 1;
        }
    };

    // EN: Create a bit cursor borrowing bytes and starting on a byte boundary.
    // RU: Создать курсор в заимствованном массиве с начала нового байта.
    var writer = function(bytes) {
        var space = 0;
        var index = bytes.length - 1;
        var current = 0;
        return function(value, width) {
            var bits = Math.floor(value);
            while (width) {
                if (!space) {
                    index = index + 1;
                    current = 0;
                    space = 8;
                }
                var take = Math.min(space, width);
                width = width - take;
                space = space - take;
                var part = (bits >>> width) & ((1 << take) - 1);
                current = current | (part << space);
                bytes[index] = current;
            }
        };
    };

    // EN: Count significant bits of the largest signed magnitude after folding
    // negatives into their ones' complement. Add one bit for the common sign.
    // RU: Посчитать значащие биты максимума с обратным кодом отрицательных
    // чисел. Добавить один бит для общего знакового размера.
    var widthOf = function(a, b, c, d) {
        var maximum = Math.max(Math.max(a, b), Math.max(c, d));
        var minimum = Math.min(Math.min(a, b), Math.min(c, d));
        maximum = Math.ceil(Math.max(maximum, 0 - 1 - minimum));
        var width = 1;
        if (maximum >>> 16) {
            maximum = maximum >>> 16;
            width = width + 16;
        }
        if (maximum >>> 8) {
            maximum = maximum >>> 8;
            width = width + 8;
        }
        if (maximum >>> 4) {
            maximum = maximum >>> 4;
            width = width + 4;
        }
        if (maximum >>> 2) {
            maximum = maximum >>> 2;
            width = width + 2;
        }
        if (maximum >>> 1) {
            maximum = maximum >>> 1;
            width = width + 1;
        }
        return Math.max(2, width + !!maximum);
    };

    // EN: Append a rectangle from logical pixel bounds, encoded in twips.
    // RU: Добавить прямоугольник из координат в пикселях, записав их в твипах.
    var rect = function(bytes, bounds) {
        var x0 = Math.floor(bounds[0] * 20);
        var y0 = Math.floor(bounds[1] * 20);
        var x1 = Math.ceil(bounds[2] * 20);
        var y1 = Math.ceil(bounds[3] * 20);
        var width = widthOf(x0, x1, y0, y1);
        var put = writer(bytes);
        var first = put(width, 5);
        var written = put(x0, width);
        var written = put(x1, width);
        var written = put(y0, width);
        var written = put(y1, width);
    };

    // EN: Append an affine SWF matrix with 16.16 scale/skew and twip translation.
    // RU: Добавить матрицу SWF с масштабом и скосом 16.16 и сдвигом в твипах.
    var matrix = function(bytes, value) {
        var put = writer(bytes);
        var a = Math.round(value[0] * 65536);
        var b = Math.round(value[1] * 65536);
        var c = Math.round(value[2] * 65536);
        var d = Math.round(value[3] * 65536);
        var x = Math.round(value[4] * 20);
        var y = Math.round(value[5] * 20);
        var scaled = !!(a - 65536) + !!(d - 65536);
        var skewed = !!b + !!c;
        var written = put(!!scaled * 1, 1);
        if (scaled) {
            var width = widthOf(a, d, 0, 0);
            var written = put(width, 5);
            var written = put(a, width);
            var written = put(d, width);
        }
        var written = put(!!skewed * 1, 1);
        if (skewed) {
            var width = widthOf(b, c, 0, 0);
            var written = put(width, 5);
            var written = put(b, width);
            var written = put(c, width);
        }
        var width = 0;
        if (!!x + !!y) {
            width = widthOf(x, y, 0, 0);
        }
        var written = put(width, 5);
        var written = put(x, width);
        var written = put(y, width);
    };

    // EN: Append a standard short or long SWF tag header to bytes.
    // RU: Добавить стандартный короткий или длинный заголовок тега SWF.
    var header = function(bytes, tag, length) {
        var short = Math.min(63, length);
        var saved = scalar(bytes, 64 * tag + short, 2);
        if (!(short - 63)) {
            var saved = scalar(bytes, length, 4);
        }
    };
    return [scalar, writer, widthOf, rect, matrix, header];
};
