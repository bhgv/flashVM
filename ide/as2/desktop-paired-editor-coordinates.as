// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Attach scalar and viewport operations to the worker-owned model.
// RU: Добавить операции со скалярами и областью просмотра модели потока.
setDesktopEditorCoordinates = function(model) {
    // EN: One class per ASCII code, grouped in 32-code blocks.
    // RU: По классу на код ASCII, группы по 32 кода.
    var ascii = "00000000000000000000000000000000" + "02222222222222221111111111222222" +
        "21111111111111111111111111122221" + "21111111111111111111111111122222";

    // EN: Classify scalars into spacing, identifiers and punctuation.
    // RU: Разделить скаляры на пробелы, идентификаторы и пунктуацию.
    model.classify = function(c) {
        var group = 1;
        if (!Math.max(0, c - 127)) {
            group = ascii.charCodeAt(c) - 48;
        }
        return group;
    };
    model.wordClass = function(position) {
        return model.classify(model.text.charCodeAt(position));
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
    // EN: Scroll by viewport rows and keep the last page filled.
    // RU: Прокрутить до строки вида, сохраняя заполнение последней страницы.
    model.scrollTo = function(line) {
        var target = Math.max(1, Math.min(line, model.lineCount - model.rows + 1));
        var moved = model.scroll(target - model.line);
    };
    // EN: Convert a one-based source line and a zero-based scalar column.
    // RU: Преобразовать строку от единицы и столбец Unicode от нуля.
    model.sourcePoint = function(line, column) {
        var start = 0;
        var row = 1;
        while (Math.max(0, line - row) * !Math.max(0, 0 - start)) {
            var newline = model.text.indexOf("\n", start);
            start = newline + !!(newline + 1);
            row = row + 1;
        }
        if (start + 1) {
            var end = model.text.indexOf("\n", start);
            if (!(end + 1)) {
                end = model.text.length;
            }
            start = start + model.units(model.text.substring(start, end), column);
        }
        return start;
    };

    // EN: Reveal the caret by the smallest whole-line shift the current page needs.
    // RU: Сдвинуть страницу на минимальное число строк для показа каретки.
    model.reveal = function() {
        var row = model.lineStart(model.caret);
        while (Math.max(0, model.top - row)) {
            var applied = model.scroll(0 - 1);
        }
        var end = model.top;
        var lines = 1;
        var text = model.text;
        var page = model.projectedRows;
        var onPage = page && page[0] == model.change && page[1] == end && row < page[5];
        // EN: The cached page bounds both visible rows and the UTF-16 span.
        // RU: Страница в кэше ограничивает видимые строки и диапазон UTF-16.
        var visible = onPage && page[2] == model.rows && model.caret - end <= 4095;
        if (!visible) {
            if (onPage) {
                text = page[3];
                row = row - end;
                end = 0;
            }
            while (row > end) {
                end = text.indexOf("\n", end) + 1;
                lines = lines + 1;
            }
            while (lines > model.rows || (model.caret - model.top > 4095 && lines > 1)) {
                var applied = model.scroll(1);
                lines = lines - 1;
            }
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


// EN: Read the caret's logical line even when scrolling left it outside the viewport.
// RU: Узнать логическую строку курсора, даже если прокрутка увела его за пределы окна.
desktopEditorCaretLine = function(model) {
    var target = model.lineStart(model.caret);
    var at = model.top;
    var line = model.line;
    while (Math.max(0, target - at)) {
        at = model.text.indexOf("\n", at) + 1;
        line = line + 1;
    }
    while (Math.max(0, at - target)) {
        at = model.lineStart(at - 1);
        line = line - 1;
    }
    return line;
};
