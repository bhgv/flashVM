// Copyright (c) 2026 bhgv
// EN: Produce bounded source, gutter and selection values for the movie owner.
// RU: Подготовить ограниченные значения текста, номеров и выделения для владельца SWF.


// EN: Read the model's visible lines using scalar coordinates for TextField.
// RU: Прочитать видимые строки модели в символьных координатах TextField.
projectDesktopEditor = function(model, sequence) {
    // EN/RU: Stay inside the native TextField's 4096-scalar budget / Соблюдать лимит TextField в 4096 скаляров.
    var first = model.top;
    var window = model.text.substr(first, 4097);
    var lines = window.split("\n", model.rows);
    var gutter = [];
    var length = 0;
    var rows = 0;
    while (Math.max(0, lines.length - rows) * Math.max(0, 4096 - length)) {
        var numbered = gutter.push((model.line + rows).toString());
        length = length + lines[rows].length + 1;
        rows = rows + 1;
    }
    model.visibleRows = Math.max(1, rows);
    var end = first + Math.min(window.length, length);
    var base = first;
    if (!(model.line - model.projectionLine)) {
        first = Math.max(base, model.projectionStart);
    }
    if (!(model.lineStart(model.caret) - base)) {
        if (Math.max(0, first - model.caret)) {
            first = Math.max(base, model.caret - 3840);
        }
        if (Math.max(0, model.caret - first - 4094)) {
            first = model.caret - 256;
        }
    }
    if (first - base) {
        var newline = model.text.indexOf("\n", first);
        end = model.text.length;
        if (newline + 1) {
            end = newline + 1;
        }
        first = first + model.low(model.text.charCodeAt(first));
    }
    model.projectionLine = model.line;
    model.projectionStart = first;
    end = Math.min(end, first + 4096);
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
    var view = [sequence, "view", text, gutter.join("\n"), "", [first, anchor, point, column, model.caret, model.anchor, model.lineCount, model.visibleRows],
        model.change, model.line];
    var mark = model.compilerDiagnostic;
    if (mark && model.change == mark[2] && mark[0] <= end && mark[1] >= first) {
        var start = model.scalars(text, 0, Math.max(first, mark[0]) - first);
        var finish = model.scalars(text, 0, Math.min(end, mark[1]) - first);
        view[9] = [start, finish, mark[3]];
    }
    return view;
};
