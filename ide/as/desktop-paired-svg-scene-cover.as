// Copyright (c) 2026 bhgv
// EN: Export the visible first exposure as ordinary SVG artwork.
// RU: Экспортировать первую видимую экспозицию обычными элементами SVG.


// EN: Return an SVG cover writer for the model and its canonical path writer.
// RU: Вернуть запись предпросмотра для модели и её канонических контуров.
desktopSVGSceneCover = function(model, write) {
    // EN: Bake the placed vector into logical SVG coordinates for frame one.
    // RU: Перенести размещённый вектор в координаты первого кадра SVG.
    var bake = function(art, matrix, name) {
        var source = art[3];
        var nodes = [];
        var at = 0;
        while (Math.max(0, source.length - at)) {
            var node = source[at].slice();
            var verb = node[0];
            var pairs = 1 + !(verb - 2) + 2 * !(verb - 3) - !(verb - 4);
            var part = 0;
            while (Math.max(0, pairs - part)) {
                var pos = 1 + part * 2;
                var x = node[pos];
                var y = node[pos + 1];
                node[pos] = Math.max(0, Math.min(1000, Math.round(matrix[0] * x + matrix[2] * y + matrix[4])));
                node[pos + 1] = Math.max(0, Math.min(600, Math.round(matrix[1] * x + matrix[3] * y + matrix[5])));
                part = part + 1;
            }
            var added = nodes.push(node);
            at = at + 1;
        }
        return [art[0], art[1], art[2], nodes, art[4], 0, name];
    };

    return function(scene) {
        var shapes = model.scenePaths(scene, 1);
        var cover = [];
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            var preview = shape;
            if (shape[7]) {
                var description = model.describeInstance(shape, scene[1]);
                var art = description[0];
                var matrix = description[1];
                if (description[2]) {
                    var name = "";
                    if (shape[6]) {
                        name = " id=\"" + shape[6] + "\"";
                    }
                    var image = cover.push("  <image" + name + " width=\"" + art[1] + "\" height=\"" + art[2] +
                        "\" transform=\"matrix(" + matrix.join(" ") + ")\" href=\"data:image/" + art[0] +
                        ";base64," + art[3] + "\"/>\n");
                    preview = false;
                } else {
                    preview = bake(art, matrix, shape[6]);
                }
            }
            if (preview) {
                var plain = write([preview], false);
                var item = cover.push(plain.substring(plain.indexOf("\n") + 1, plain.indexOf("</svg>")));
            }
            at = at + 1;
        }
        return cover.join("");
    };
};
