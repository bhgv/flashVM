// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Attach scalar and viewport operations to the worker-owned model.
// RU: Добавить операции со скалярами и областью просмотра модели потока.
setDesktopEditorCoordinates = function(model) {
    // EN: Classify scalars into spacing, identifiers and punctuation.
    // RU: Разделить скаляры на пробелы, идентификаторы и пунктуацию.
    model.wordClass = function(position) {
        var c = model.text.charCodeAt(position);
        var group = 2;
        if (!Math.max(0, c - 32)) {
            group = 0;
        } else {
            if (!Math.max(0, 48 - c) * !Math.max(0, c - 57) +
                !Math.max(0, 65 - c) * !Math.max(0, c - 90) +
                !Math.max(0, 97 - c) * !Math.max(0, c - 122) +
                !(c - 95) + Math.max(0, c - 127)) {
                group = 1;
            }
        }
        return group;
    };
    model.word = function(position, direction) {
        var next = model.step(position, direction);
        var group = model.wordClass(Math.min(next, position));
        while ((next - position) * !(model.wordClass(Math.min(next, position)) - group)) {
            position = next;
            next = model.step(position, direction);
        }
        if (!(direction - 1)) {
            while ((next - position) * !model.wordClass(position)) {
                position = next;
                next = model.step(position, direction);
            }
        }
        return position;
    };

    // EN: Move the viewport by logical lines, retaining its absolute number.
    // RU: Двигать вид по логическим строкам с сохранением абсолютного номера.
    model.scroll = function(delta) {
        while (Math.max(0, delta)) {
            var next = model.text.indexOf("\n", model.top);
            if (next + 1) {
                model.top = next + 1;
                model.line = model.line + 1;
                delta = delta - 1;
            } else {
                delta = 0;
            }
        }
        while (Math.max(0, 0 - delta) * model.top) {
            model.top = model.lineStart(model.top - 1);
            model.line = model.line - 1;
            delta = delta + 1;
        }
    };
    model.reveal = function() {
        var row = model.lineStart(model.caret);
        while (Math.max(0, model.top - row)) {
            var applied = model.scroll(0 - 1);
        }
        var end = model.top;
        var i = 1;
        while (Math.max(0, model.rows - i) * Math.max(0, row - end)) {
            end = model.text.indexOf("\n", end) + 1;
            i = i + 1;
        }
        while (Math.max(0, row - end)) {
            end = model.text.indexOf("\n", end) + 1;
            var applied = model.scroll(1);
        }
    };

    // EN: Update the cursor, optionally extending from the original anchor.
    // RU: Обновить курсор, при необходимости сохранив опору выделения.
    model.move = function(position, extend) {
        model.caret = position;
        if (!extend) {
            model.anchor = position;
        }
        var applied = model.reveal();
    };

    model.limit = model.scalars(model.text, 0, model.text.length);
    model.anchor = model.units(model.text, model.pendingAnchor);
    model.caret = model.units(model.text, model.pendingCaret);
    var positioned = model.reveal();
};
