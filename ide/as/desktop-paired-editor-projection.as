// Copyright (c) 2026 bhgv
// EN: Produce bounded source, gutter and selection values for the movie owner.
// RU: Подготовить ограниченные значения текста, номеров и выделения для владельца SWF.


// EN: Read the model's visible lines using scalar coordinates for TextField.
// RU: Прочитать видимые строки модели в символьных координатах TextField.
projectDesktopEditor = function(model, colorize, sequence) {
    var first = model.top;
    var end = first;
    var gutter = "";
    var rows = 0;
    var more = true;
    while (more * Math.max(0, model.rows - rows) * Math.max(0, 8192 - end + first)) {
        if (rows) {
            gutter = gutter + "\n";
        }
        gutter = gutter + (model.line + rows).toString();
        rows = rows + 1;
        var next = model.text.indexOf("\n", end);
        if (next + 1) {
            end = next + 1;
        } else {
            end = model.text.length;
            more = false;
        }
    }
    if (Math.max(0, model.caret - first - 8190) * !(model.lineStart(model.caret) - first)) {
        first = model.caret - 256;
        first = first + model.low(model.text.charCodeAt(first));
    }
    end = Math.min(end, first + 8192);
    if (Math.max(0, model.text.length - end)) {
        end = end - model.low(model.text.charCodeAt(end));
    }
    var text = model.text.substring(first, end);
    var anchor = model.scalars(model.text, first, Math.max(first, Math.min(end, model.anchor)));
    var caret = model.scalars(model.text, first, Math.max(first, Math.min(end, model.caret)));
    var column = model.scalars(model.text, Math.max(first, model.lineStart(model.caret)), model.caret);
    var point = caret;
    if (Math.max(0, first - model.caret) + Math.max(0, model.caret - end)) {
        point = 0 - 1;
    }
    var colors = colorize(first, end);
    return [sequence, "view", text, gutter, colors, [first, anchor, point, column], model.change, model.line];
};
