// Copyright (c) 2026 bhgv
// EN: Update the cursor and selection on the editor's AS worker.
// RU: Обновлять курсор и выделение в потоке редактора AS.


// EN: Return a movement handler for the worker-owned model.
// RU: Вернуть обработчик перемещений для модели своего потока.
makeDesktopEditorNavigation = function(model) {
    // EN: Resolve an adjacent logical line with the remembered scalar column.
    // RU: Найти соседнюю логическую строку с сохранением символьного столбца.
    var vertical = function(delta, shift) {
        var start = model.lineStart(model.caret);
        if (!(model.column + 1)) {
            model.column = model.scalars(model.text, start, model.caret);
        }
        while (Math.max(0, delta)) {
            var next = model.text.indexOf("\n", start);
            if (next + 1) {
                start = next + 1;
                delta = delta - 1;
            } else {
                delta = 0;
            }
        }
        while (Math.max(0, 0 - delta) * start) {
            start = model.lineStart(start - 1);
            delta = delta + 1;
        }
        var end = model.lineEnd(start);
        var applied = model.move(start + model.units(model.text.substring(start, end), model.column), shift);
    };

    // EN: Move by Unicode characters, words, lines or pages.
    // RU: Перемещаться по символам Unicode, словам, строкам и страницам.
    return function(code, control, shift) {
        var first = Math.min(model.anchor, model.caret);
        var last = Math.max(model.anchor, model.caret);
        if (!(code - 37) + !(code - 39)) {
            var right = !(code - 39);
            var direction = 2 * right - 1;
            var position = model.step(model.caret, direction);
            if (control) {
                position = model.word(model.caret, direction);
            }
            if (!shift * (last - first)) {
                position = first + right * (last - first);
            }
            model.column = 0 - 1;
            var applied = model.move(position, shift);
        }
        if (!(code - 35) + !(code - 36)) {
            var ending = !(code - 35);
            var target = model.lineStart(model.caret);
            if (ending) {
                target = model.lineEnd(model.caret);
            }
            if (control) {
                target = ending * model.text.length;
            }
            model.column = 0 - 1;
            var applied = model.move(target, shift);
        }
        if (!(code - 33) + !(code - 34) + !(code - 38) + !(code - 40)) {
            var down = !(code - 34) + !(code - 40);
            var lines = 1 + (model.rows - 1) * (!(code - 33) + !(code - 34));
            vertical((2 * down - 1) * lines, shift);
        }
    };
};
