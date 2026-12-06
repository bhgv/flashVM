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
                node[pos] = Math.max(0 - 4000, Math.min(5000, Math.round(matrix[0] * x + matrix[2] * y + matrix[4])));
                node[pos + 1] = Math.max(0 - 2400, Math.min(3000, Math.round(matrix[1] * x + matrix[3] * y + matrix[5])));
                part = part + 1;
            }
            var added = nodes.push(node);
            at = at + 1;
        }
        var baked = [art[0], art[1], art[2], nodes, art[4], 0, name];
        baked[9] = art[9];
        return baked;
    };

    // EN: Return one optional SVG ID attribute from a validated project name.
    // RU: Вернуть необязательный атрибут ID из проверенного имени проекта.
    var id = function(name) {
        var value = "";
        if (name) {
            value = " id=\"" + name + "\"";
        }
        return value;
    };

    // EN: Write one resolved vector or image leaf into the first-frame cover.
    // RU: Записать развёрнутый контур или изображение в вид первого кадра.
    var leaf = function(cover, part, name) {
        var art = part[0];
        var matrix = part[1];
        if (part[2]) {
            var image = cover.push("  <image" + id(name) + " width=\"" + art[1] + "\" height=\"" + art[2] +
                "\" transform=\"matrix(" + matrix.join(" ") + ")\" href=\"data:image/" + art[0] +
                ";base64," + art[3] + "\"/>\n");
        } else {
            var preview = art;
            if (matrix) {
                preview = bake(art, matrix, name);
            } else {
                preview = art.slice();
                preview[6] = name;
            }
            var plain = write([preview], false, cover.length + "_");
            var item = cover.push(plain.substring(plain.indexOf("\n") + 1, plain.indexOf("</svg>")));
        }
    };

    return function(scene) {
        var shapes = model.scenePaths(scene, 1);
        var cover = [];
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            var parts = model.paintParts(shape, scene[1]);
            var group = !!shape[7] * !scene[1][shape[7] - 1][1].indexOf("g");
            if (parts.length) {
                if (group) {
                    var opened = cover.push("  <g" + id(shape[6]) + ">\n");
                    var index = 0;
                    while (Math.max(0, parts.length - index)) {
                        var item = leaf(cover, parts[index], "");
                        index = index + 1;
                    }
                    var closed = cover.push("  </g>\n");
                } else {
                    var item = leaf(cover, parts[0], shape[6]);
                }
            }
            at = at + 1;
        }
        return cover.join("");
    };
};
