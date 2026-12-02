// Copyright (c) 2026 bhgv
// EN: Read normalized SVG snapshots and write editable paths with their object IDs.
// RU: Читать нормализованные снимки SVG и записывать редактируемые пути с их ID.


// EN: Return readers and a writer for canonical SVG from the file owner.
// RU: Вернуть чтение и запись канонического SVG от файлового владельца.
desktopSVGCodec = function() {
    var verbs = "MLQCZ";
    var decode = function(path) {
        var words = path.split(" ");
        var nodes = [];
        var at = 0;
        while (Math.max(0, words.length - at) * words[at].length) {
            var verb = verbs.indexOf(words[at]);
            var pairs = 1 + !(verb - 2) + 2 * !(verb - 3) - !(verb - 4);
            var node = [verb, 0, 0, 0, 0, 0, 0];
            var point = 0;
            while (Math.max(0, pairs - point)) {
                var place = 1 + 2 * point;
                if (!(point + 1 - pairs)) {
                    place = 1;
                } else {
                    place = place + 2;
                }
                node[place] = words[at + 1 + 2 * point] * 1;
                node[place + 1] = words[at + 2 + 2 * point] * 1;
                point = point + 1;
            }
            var appended = nodes.push(node);
            at = at + 1 + 2 * pairs;
        }
        return nodes;
    };
    var encode = function(nodes) {
        var words = [];
        var at = 0;
        while (Math.max(0, nodes.length - at)) {
            var node = nodes[at];
            var verb = node[0];
            var added = words.push(verbs.substr(verb, 1));
            if (!(verb - 2) + !(verb - 3)) {
                added = words.push(node[3], node[4]);
            }
            if (!(verb - 3)) {
                added = words.push(node[5], node[6]);
            }
            if (verb - 4) {
                added = words.push(node[1], node[2]);
            }
            at = at + 1;
        }
        return words.join(" ") + " ";
    };
    var attribute = function(tag, key) {
        var start = tag.indexOf(" " + key + "=\"");
        var result = "";
        if (start + 1) {
            var end = start + key.length + 3;
            result = tag.substring(end, tag.indexOf("\"", end));
        }
        return result;
    };
    var shapes = function(source) {
        var paths = source.split("<path ");
        var list = [];
        var at = 1;
        while (Math.max(0, paths.length - at)) {
            var tag = " " + paths[at];
            var fill = attribute(tag, "fill");
            var solid = !fill.indexOf("#");
            var color = fill;
            if (!solid) {
                color = attribute(tag, "stroke");
            }
            var width = attribute(tag, "stroke-width");
            var thickness = 0;
            if (width) {
                thickness = width * 1;
            }
            var added = list.push([("0x" + color.substr(1)) * 1, thickness,
                solid, decode(attribute(tag, "d")), attribute(tag, "data-flashvm-joins"), 0,
                attribute(tag, "id")]);
            at = at + 1;
        }
        return list;
    };
    var snapshot = function(list, metadata) {
        var lines = ["<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1000\" height=\"600\" viewBox=\"0 0 1000 600\">\n"];
        if (metadata) {
            var added = lines.push(metadata);
        }
        var at = 0;
        while (Math.max(0, list.length - at)) {
            var shape = list[at];
            var hex = "000000" + shape[0].toString(16);
            var color = "#" + hex.substr(0 - 6);
            var fill = "none";
            var stroke = "none";
            var attrs = "";
            if (shape[2]) {
                fill = color;
            }
            if (shape[1]) {
                stroke = color;
                attrs = " stroke-width=\"" + shape[1] + "\"";
            }
            if (shape[4]) {
                attrs = attrs + " data-flashvm-joins=\"" + shape[4] + "\"";
            }
            if (shape[6]) {
                attrs = attrs + " id=\"" + shape[6] + "\"";
            }
            var added = lines.push("  <path fill=\"" + fill + "\" stroke=\"" + stroke + "\"" + attrs +
                " d=\"" + encode(shape[3]) + "\"/>\n");
            at = at + 1;
        }
        var end = lines.push("</svg>\n");
        return lines.join("");
    };
    return [decode, shapes, snapshot, encode];
};
