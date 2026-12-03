// Copyright (c) 2026 bhgv
// EN: Read and write standalone SVG appearance attributes and gradients.
// RU: Читать и записывать оформление и градиенты обычного SVG.


// EN: Return appearance readers and writers for canonical path tags.
// RU: Вернуть чтение и запись оформления канонических тегов пути.
desktopSVGCodecPaint = function(attribute) {
    // EN/RU: Format a canonical SVG color / Записать канонический цвет SVG.
    var hex = function(color) {
        return "#" + ("000000" + color.toString(16)).substr(0 - 6);
    };

    // EN: Read normalized path appearance including a two-stop gradient reference.
    // RU: Прочитать каноническое оформление, включая двухцветный градиент.
    var appearance = function(source, tag) {
        var fill = attribute(tag, "fill");
        var stroke = attribute(tag, "stroke");
        var solid = !fill.indexOf("#");
        var start = fill;
        var gradient = 0 - 1;
        if (!fill.indexOf("url(#")) {
            var id = fill.substring(5, fill.length - 1);
            var definition = source.indexOf("<linearGradient id=\"" + id + "\"");
            var stops = source.substring(definition, source.indexOf("</linearGradient>", definition)).split("<stop ");
            start = attribute(" " + stops[1], "stop-color");
            var end = attribute(" " + stops[2], "stop-color");
            gradient = ("0x" + end.substr(1)) * 1;
            solid = true;
        }
        var line = 0;
        var width = 0;
        if (!stroke.indexOf("#")) {
            line = ("0x" + stroke.substr(1)) * 1;
            width = attribute(tag, "stroke-width") * 1;
        }
        var color = line;
        if (solid) {
            color = ("0x" + start.substr(1)) * 1;
        }
        var f = attribute(tag, "fill-opacity");
        var s = attribute(tag, "stroke-opacity");
        var paint = false;
        if (f.length + s.length + !!(gradient + 1) + solid * !!width * !!(line - color) +
            !!attribute(tag, "data-flashvm-painted")) {
            var fa = 100;
            var sa = 100;
            if (f.length) {
                fa = Math.round(f * 100);
            }
            if (s.length) {
                sa = Math.round(s * 100);
            }
            paint = [line, fa, sa, gradient];
        }
        return [color, width, solid, paint];
    };

    // EN: Append a gradient definition when needed and return path attribute values.
    // RU: Добавить определение градиента и вернуть значения атрибутов пути.
    var serialize = function(shape, prefix, at, lines) {
        var color = hex(shape[0]);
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
        var style = shape[9];
        if (style) {
            attrs = attrs + " data-flashvm-painted=\"1\"";
            if (shape[1]) {
                stroke = hex(style[0]);
            }
            if (style[1] - 100) {
                attrs = attrs + " fill-opacity=\"" + style[1] / 100 + "\"";
            }
            if (style[2] - 100) {
                attrs = attrs + " stroke-opacity=\"" + style[2] / 100 + "\"";
            }
            if (shape[2] * (style[3] + 1)) {
                var id = "flashvm:fill" + prefix + at;
                var added = lines.push("<defs><linearGradient id=\"" + id + "\"><stop offset=\"0\" stop-color=\"" +
                    color + "\"/><stop offset=\"1\" stop-color=\"" + hex(style[3]) + "\"/></linearGradient></defs>\n");
                fill = "url(#" + id + ")";
            }
        }
        return [fill, stroke, attrs];
    };
    return [appearance, serialize];
};
