// Copyright (c) 2026 bhgv
// EN: Produce bounded source, gutter and selection values for the movie owner.
// RU: Подготовить ограниченные значения текста, номеров и выделения для владельца SWF.


// EN: Cache the visible logical rows for this model revision, top and height.
// RU: Сохранить видимые логические строки для ревизии, начала и высоты вида.
desktopEditorVisibleRows = function(model) {
    var cached = model.projectedRows;
    if (!cached || cached[0] != model.change || cached[1] != model.top || cached[2] != model.rows) {
        var window = model.text.substr(model.top, 4097);
        var lines = window.split("\n", model.rows);
        var gutter = [];
        var length = 0;
        var rows = 0;
        while (rows < lines.length && length < 4096) {
            var numbered = gutter.push((model.line + rows).toString());
            length = length + lines[rows].length + 1;
            rows = rows + 1;
        }
        model.visibleRows = Math.max(1, rows);
        cached = [model.change, model.top, model.rows, window, gutter.join("\n"),
            model.top + Math.min(window.length, length)];
        model.projectedRows = cached;
    }
    return cached;
};


// EN: Read the model's visible lines using scalar coordinates for TextField.
// RU: Прочитать видимые строки модели в символьных координатах TextField.
projectDesktopEditor = function(model, sequence, visibleRows) {
    // EN/RU: Stay inside the native TextField's 4096-scalar budget / Соблюдать лимит TextField в 4096 скаляров.
    var page = visibleRows(model);
    var base = model.top;
    var first = base;
    var end = page[5];
    var rowStart = model.lineStart(model.caret);
    if (model.line == model.projectionLine) {
        first = Math.max(base, model.projectionStart);
    }
    if (rowStart == base) {
        if (first > model.caret) {
            first = Math.max(base, model.caret - 3840);
        }
        if (model.caret > first + 4094) {
            first = model.caret - 256;
        }
    }
    if (first != base) {
        var newline = model.text.indexOf("\n", first);
        end = model.text.length;
        if (newline >= 0) {
            end = newline + 1;
        }
        first = first + model.low(model.text.charCodeAt(first));
    }
    model.projectionLine = model.line;
    model.projectionStart = first;
    end = Math.min(end, first + 4096);
    if (end < model.text.length) {
        end = end - model.low(model.text.charCodeAt(end));
    }
    var text = page[3].substr(0, end - first);
    if (first != base) {
        text = model.text.substring(first, end);
    }
    var caret = model.scalars(text, 0, Math.max(0, Math.min(end, model.caret) - first));
    var anchor = caret;
    if (model.anchor != model.caret) {
        anchor = model.scalars(text, 0, Math.max(0, Math.min(end, model.anchor) - first));
    }
    var start = Math.max(first, rowStart);
    var column = caret;
    if (model.caret < first || model.caret > end) {
        column = model.scalars(model.text, start, model.caret);
    } else {
        if (start != first) {
            column = model.scalars(text, start - first, model.caret - first);
        }
    }
    var point = caret;
    if (model.caret < first || model.caret > end) {
        point = 0 - 1;
    }
    var view = [sequence, "view", text, page[4], "", [first, anchor, point, column, model.caret, model.anchor, model.lineCount, model.visibleRows],
        model.change, model.line];
    var mark = model.compilerDiagnostic;
    if (mark && model.change == mark[2] && mark[0] <= end && mark[1] >= first) {
        var start = model.scalars(text, 0, Math.max(first, mark[0]) - first);
        var finish = model.scalars(text, 0, Math.min(end, mark[1]) - first);
        view[9] = [start, finish, mark[3]];
    }
    return view;
};
