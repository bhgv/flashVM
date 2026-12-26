// Copyright (c) 2026 bhgv
// EN: Apply source editing keys inside the owning AS worker.
// RU: Обрабатывать клавиши редактирования в потоке-владельце AS.


// EN: Return one key handler which only uses the worker-owned model.
// RU: Вернуть обработчик, работающий только с моделью своего потока.
makeDesktopEditorKeys = function(model) {
    // EN: Indent the selected logical lines as one reversible replacement.
    // RU: Изменить отступ выбранных строк одной обратимой правкой.
    var indent = function(first, last, reverse) {
        var start = model.lineStart(first);
        var end = model.lineEnd(last);
        if ((last - first) * !(model.lineStart(last) - last)) {
            end = model.lineEnd(last - 1);
        }
        var lines = model.text.substring(start, end).split("\n");
        var i = 0;
        while (Math.max(0, lines.length - i)) {
            if (reverse) {
                var count = 0;
                if (!lines[i].indexOf("\t")) {
                    count = 1;
                } else {
                    while (Math.max(0, 4 - count) * !(lines[i].charCodeAt(count) - 32)) {
                        count = count + 1;
                    }
                }
                lines[i] = lines[i].substr(count);
            } else {
                lines[i] = "    " + lines[i];
            }
            i = i + 1;
        }
        var applied = model.replace(start, end, lines.join("\n"), !!(first - last));
    };

    // EN: Execute one editing key or committed Unicode insertion (code 0).
    // RU: Выполнить клавишу редактирования или вставку Unicode (код 0).
    return function(code, control, shift, insertion) {
        var first = Math.min(model.anchor, model.caret);
        var last = Math.max(model.anchor, model.caret);
        if (!code) {
            var applied = model.replace(first, last, insertion, false);
        }
        if (control * !(code - 65)) {
            model.anchor = 0;
            var applied = model.move(model.text.length, true);
        }
        if (control * (!(code - 90) + !(code - 89))) {
            var applied = model.history(!!(shift + !(code - 89)));
        }
        if (!(code - 9)) {
            if ((last - first) + shift) {
                indent(first, last, shift);
            } else {
                var column = model.scalars(model.text, model.lineStart(first), first);
                var spaces = "    ";
                var applied = model.replace(first, last, spaces.substr(0, 4 - column + Math.floor(column / 4) * 4), false);
            }
        }
        if (!(code - 13)) {
            var start = model.lineStart(first);
            var at = start;
            var width = 0;
            while (Math.max(0, first - at) * (!(model.text.charCodeAt(at) - 32) + !(model.text.charCodeAt(at) - 9))) {
                var tab = !(model.text.charCodeAt(at) - 9);
                width = width + 1 + tab * (3 - width + Math.floor(width / 4) * 4);
                at = at + 1;
            }
            var newline = "\n";
            var separator = model.text.indexOf("\n");
            if (Math.max(0, separator) * !(model.text.charCodeAt(separator - 1) - 13)) {
                newline = "\r\n";
            }
            var space = " ";
            while (width) {
                var half = Math.floor(width / 2);
                if (width - half * 2) {
                    newline = newline + space;
                }
                width = half;
                if (width) {
                    space = space + space;
                }
            }
            var applied = model.replace(first, last, newline, false);
        }
        if (!(code - 8) + !(code - 46)) {
            if (!(first - last)) {
                var direction = 2 * !(code - 46) - 1;
                var removed = model.step(first, direction);
                if (control) {
                    removed = model.word(first, direction);
                }
                first = Math.min(removed, first);
                last = Math.max(removed, last);
            }
            if (last - first) {
                var applied = model.replace(first, last, "", false);
            }
        }
    };
};
