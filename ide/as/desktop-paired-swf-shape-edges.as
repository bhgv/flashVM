// Copyright (c) 2026 bhgv
// EN: Encode the edge records for SWF shape paths.
// RU: Записывать рёбра контуров фигур SWF.


// EN: Return a writer with the supplied signed bit-width and cubic encoder.
// RU: Вернуть запись рёбер с заданным расчётом битов и кодировщиком кубик.
desktopSWFShapeEdges = function(widthOf, cubic) {
    // EN: Encode paths in contour order; point and style state stays private.
    // RU: Записывать рёбра по порядку контуров, удерживая текущую точку и стиль.
    return function(put, nodes, filled, stroked) {
        var x = 0;
        var y = 0;
        var startX = 0;
        var startY = 0;
        var styled = false;
        var strokeOff = false;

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
                if (styled * filled * (Math.abs(x - startX) + Math.abs(y - startY))) {
                    if (stroked) {
                        var style = put(8, 6);
                        var style = put(0, 1);
                        strokeOff = true;
                    }
                    var closed = line(startX, startY);
                }
                x = endX;
                y = endY;
                startX = x;
                startY = y;
                var enableStroke = stroked * (!styled + !!strokeOff);
                var saved = put(1 + !styled * 4 * filled + 8 * enableStroke, 6);
                var width = widthOf(x, y, 0, 0);
                var saved = put(width, 5);
                var saved = put(x, width);
                var saved = put(y, width);
                if (!styled * filled) {
                    var saved = put(1, 1);
                }
                if (enableStroke) {
                    var saved = put(1, 1);
                }
                styled = true;
                strokeOff = false;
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
        if (styled * filled * (Math.abs(x - startX) + Math.abs(y - startY))) {
            if (stroked) {
                var style = put(8, 6);
                var style = put(0, 1);
            }
            var closed = line(startX, startY);
        }
        var end = put(0, 6);
    };

};
