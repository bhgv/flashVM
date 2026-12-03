// Copyright (c) 2026 bhgv
// EN: Produce bounded source, gutter and selection values for the movie owner.
// RU: Подготовить ограниченные значения текста, номеров и выделения для владельца SWF.


// EN: Read the model's visible lines using scalar coordinates for TextField.
// RU: Прочитать видимые строки модели в символьных координатах TextField.
projectDesktopEditor = function(model, colorize, sequence) {
    var first = model.top;
    var window = model.text.substr(first, 8193);
    var lines = window.split("\n", model.rows);
    var gutter = [];
    var length = 0;
    var rows = 0;
    while (Math.max(0, lines.length - rows) * Math.max(0, 8192 - length)) {
        var numbered = gutter.push((model.line + rows).toString());
        length = length + lines[rows].length + 1;
        rows = rows + 1;
    }
    var end = first + Math.min(window.length, length);
    var base = first;
    if (Math.max(0, model.caret - first - 8190) * !(model.lineStart(model.caret) - first)) {
        var newline = model.text.indexOf("\n", first);
        end = model.text.length;
        if (newline + 1) {
            end = newline + 1;
        }
        first = model.caret - 256;
        first = first + model.low(model.text.charCodeAt(first));
    }
    end = Math.min(end, first + 8192);
    if (Math.max(0, model.text.length - end)) {
        end = end - model.low(model.text.charCodeAt(end));
    }
    var text = window.substr(0, end - first);
    if (first - base) {
        text = model.text.substring(first, end);
    }
    var caret = model.scalars(text, 0, Math.max(0, Math.min(end, model.caret) - first));
    var anchor = caret;
    if (model.anchor - model.caret) {
        anchor = model.scalars(text, 0, Math.max(0, Math.min(end, model.anchor) - first));
    }
    var start = Math.max(first, model.lineStart(model.caret));
    var column = caret;
    if (Math.abs(start - first) + Math.max(0, model.caret - end) + Math.max(0, first - model.caret)) {
        column = model.scalars(model.text, start, model.caret);
    }
    var point = caret;
    if (Math.max(0, first - model.caret) + Math.max(0, model.caret - end)) {
        point = 0 - 1;
    }
    var colors = colorize(first, text);
    return [sequence, "view", text, gutter.join("\n"), colors, [first, anchor, point, column], model.change, model.line];
};
