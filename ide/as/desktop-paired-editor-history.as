// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Attach bounded edit history to the worker-owned model.
// RU: Добавить ограниченную историю изменений модели потока.
setDesktopEditorHistory = function(model) {
    // EN: Replace a half-open range, invalidating affected lexical checkpoints.
    // RU: Заменить полуинтервал и сбросить зависимые состояния лексера.
    model.splice = function(first, last, text) {
        var count = model.limit - model.scalars(model.text, first, last) + model.scalars(text, 0, text.length);
        var admitted = !Math.max(0, count - 1048576);
        if (admitted) {
            model.limit = count;
            model.lineCount = model.lineCount + text.split("\n").length -
                model.text.substring(first, last).split("\n").length;
            while (Math.max(0, model.top - first)) {
                var applied = model.scroll(0 - 1);
            }
            model.text = model.text.substring(0, first) + text + model.text.substr(last);
            model.change = model.change + 1;
            model.changedAt = Math.min(model.changedAt, first);
            model.column = 0 - 1;
        }
        return admitted;
    };

    // EN: Record one reversible splice in the bounded worker-local history.
    // RU: Записать обратимую замену в ограниченную локальную историю.
    model.replace = function(first, last, text, select) {
        var deleted = model.text.substring(first, last);
        if (!(deleted.length - text.length) * !deleted.indexOf(text)) {
            var applied = model.move(first + text.length, false);
        } else {
            var entry = [first, deleted, text, model.anchor, model.caret, select];
            if (model.splice(first, last, text)) {
                var applied = model.undo.push(entry);
                model.historySize = model.historySize + deleted.length + text.length;
                model.redo = [];
                while (Math.max(0, model.undo.length - 64) + Math.max(0, model.historySize - 1048576)) {
                    var previous = model.undo.shift();
                    model.historySize = model.historySize - previous[1].length - previous[2].length;
                }
                model.anchor = first + text.length * !select;
                var applied = model.move(first + text.length, select);
            }
        }
    };
    model.history = function(redo) {
        var from = model.undo;
        if (redo) {
            from = model.redo;
        }
        if (from.length) {
            var entry = from.pop();
            var before = entry[2 - redo];
            var after = entry[1 + redo];
            if (model.splice(entry[0], entry[0] + before.length, after)) {
                var size = entry[1].length + entry[2].length;
                if (redo) {
                    var applied = model.undo.push(entry);
                    model.historySize = model.historySize + size;
                    model.anchor = entry[0] + after.length * !entry[5];
                    model.caret = entry[0] + after.length;
                } else {
                    var applied = model.redo.push(entry);
                    model.historySize = model.historySize - size;
                    model.anchor = entry[3];
                    model.caret = entry[4];
                }
                var applied = model.reveal();
            }
        }
    };
};
