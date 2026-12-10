// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Attach bounded edit history to the worker-owned model.
// RU: Добавить ограниченную историю изменений модели потока.
setDesktopEditorHistory = function(model) {
    // EN: Keep the visible page current for an insertion contained in one visible line.
    // RU: Обновить готовый вид при вставке внутри одной видимой строки.
    var patchPage = function(first, text) {
        var rowStart = false;
        var page = model.projectedRows;
        var end = first + text.length;
        if (page && page[0] == model.change && page[1] == model.top && page[2] == model.rows &&
            first >= model.top && (first < page[5] || first == model.text.length) &&
            first <= page[5] && page[5] + text.length <= model.top + 4096 &&
            text.indexOf("\n") < 0 && text.indexOf("\r") < 0) {
            var offset = first - model.top;
            var window = page[3];
            var line = model.top;
            if (offset > 0) {
                line = line + window.lastIndexOf("\n", offset - 1) + 1;
            }
            page[0] = model.change + 1;
            page[3] = (window.substring(0, offset) + text + window.substr(offset)).substr(0, 4097);
            page[5] = page[5] + text.length;
            rowStart = [end, line];
        }
        model.editedRow = rowStart;
    };

    // EN: Replace a half-open range, invalidating affected lexical checkpoints.
    // RU: Заменить полуинтервал и сбросить зависимые состояния лексера.
    model.splice = function(first, last, text) {
        var count = model.limit + model.scalars(text, 0, text.length);
        if (first != last) {
            count = count - model.scalars(model.text, first, last);
        }
        var admitted = count <= 1048576;
        if (admitted) {
            model.limit = count;
            model.lineCount = model.lineCount + text.split("\n").length - 1;
            if (first != last) {
                model.lineCount = model.lineCount + 1 - model.text.substring(first, last).split("\n").length;
            }
            while (model.top > first) {
                var applied = model.scroll(0 - 1);
            }
            model.editedRow = false;
            if (first == last && text.length) {
                patchPage(first, text);
            }
            var split = model.lastSplice;
            var prefix = "";
            var suffix = "";
            if (first == last && split && split[0] == first) {
                prefix = split[1];
                suffix = split[2];
            } else {
                if (first == model.text.length) {
                    prefix = model.text;
                } else {
                    prefix = model.text.substring(0, first);
                }
                if (last < model.text.length) {
                    suffix = model.text.substr(last);
                }
            }
            // EN: Keep the two sides at the splice point for the next adjacent insertion.
            // RU: Сохранить обе части в точке правки для следующей соседней вставки.
            prefix = prefix + text;
            model.text = prefix;
            if (suffix.length) {
                model.text = prefix + suffix;
            }
            model.lastSplice = [first + text.length, prefix, suffix];
            model.change = model.change + 1;
            model.changedAt = Math.min(model.changedAt, first);
            model.column = 0 - 1;
        }
        return admitted;
    };

    // EN: Retain an undo entry, evicting oldest entries above the existing bounds.
    // RU: Сохранить запись Undo, вытесняя старые записи сверх текущих ограничений.
    var remember = function(entry) {
        var kept = model.undo.push(entry);
        model.historySize = model.historySize + entry[1].length + entry[2].length;
        model.redo = [];
        while (model.undo.length > 64 || model.historySize > 1048576) {
            var previous = model.undo.shift();
            model.historySize = model.historySize - previous[1].length - previous[2].length;
        }
    };

    // EN: Record one reversible splice in the bounded worker-local history.
    // RU: Записать обратимую замену в ограниченную локальную историю.
    model.replace = function(first, last, text, select) {
        var deleted = "";
        if (first != last) {
            deleted = model.text.substring(first, last);
        }
        if (deleted == text) {
            var applied = model.move(first + text.length, false);
        } else {
            var entry = [first, deleted, text, model.anchor, model.caret, select];
            if (model.splice(first, last, text)) {
                remember(entry);
                model.anchor = first + text.length * !select;
                var applied = model.move(first + text.length, select);
            }
        }
    };

    // EN: Insert adjacent single-line key commits from operations at index.
    // Return the first unhandled index, retaining each commit's undo and revision.
    // RU: Вставить соседние однострочные фрагменты из operations начиная с index.
    // Вернуть индекс первой оставшейся команды, сохраняя Undo и ревизию каждого фрагмента.
    model.insertKeys = function(operations, index) {
        var end = index;
        var parts = [];
        var adjacent = true;
        while (adjacent && end < operations.length && operations[end][1] == 0) {
            var text = operations[end][4];
            adjacent = text.length && text.indexOf("\n") < 0 && text.indexOf("\r") < 0 &&
                !model.low(text.charCodeAt(0)) && !model.high(text.charCodeAt(text.length - 1));
            if (adjacent) {
                var appended = parts.push(text);
                end = end + 1;
            }
        }
        var position = model.caret;
        if (parts.length > 1 && model.splice(position, position, parts.join(""))) {
            var at = 0;
            while (at < parts.length) {
                var text = parts[at];
                remember([position, "", text, position, position, false]);
                position = position + text.length;
                at = at + 1;
            }
            model.change = model.change + parts.length - 1;
            if (model.editedRow) {
                model.projectedRows[0] = model.change;
            }
            var moved = model.move(position, false);
            index = end;
        }
        return index;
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
