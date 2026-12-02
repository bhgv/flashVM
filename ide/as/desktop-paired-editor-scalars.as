// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Attach UTF-16 navigation and line boundaries.
// RU: Добавить навигацию по UTF-16 и границы строк.
setDesktopEditorScalars = function(model) {
    // EN: Count or step over scalar boundaries within a UTF-16 string.
    // RU: Считать скаляры или переходить через их границы в строке UTF-16.
    model.high = function(code) {
        return !Math.max(0, 55296 - code) * !Math.max(0, code - 56319);
    };
    model.low = function(code) {
        return !Math.max(0, 56320 - code) * !Math.max(0, code - 57343);
    };
    model.units = function(text, scalars) {
        var point = 0;
        while (Math.max(0, scalars) * Math.max(0, text.length - point)) {
            point = point + 1 + model.high(text.charCodeAt(point));
            scalars = scalars - 1;
        }
        return point;
    };
    model.scalars = function(text, first, last) {
        var count = last - first;
        while (Math.max(0, last - first)) {
            count = count - model.low(text.charCodeAt(first));
            first = first + 1;
        }
        return count;
    };

    // EN: Move across a Unicode character or CRLF in direction -1/1.
    // RU: Перейти через символ Unicode или CRLF в направлении -1/1.
    model.step = function(position, direction) {
        var point = position;
        var text = model.text;
        if (!(direction - 1) * Math.max(0, text.length - point)) {
            var lead = text.charCodeAt(point);
            point = point + 1;
            if (Math.max(0, text.length - point)) {
                point = point + !!(model.high(lead) + !(lead - 13) * !(text.charCodeAt(point) - 10));
            }
        }
        if (!(direction + 1) * point) {
            point = point - 1;
            var tail = text.charCodeAt(point);
            if (point) {
                point = point - !!(model.low(tail) + !(tail - 10) * !(text.charCodeAt(point - 1) - 13));
            }
        }
        return point;
    };

    // EN: Find the logical LF/CRLF line bounds containing an insertion point.
    // RU: Найти границы логической строки LF/CRLF для позиции вставки.
    model.lineStart = function(position) {
        var first = 0;
        if (position) {
            first = model.text.lastIndexOf("\n", position - 1) + 1;
        }
        return first;
    };
    model.lineEnd = function(position) {
        var end = model.text.indexOf("\n", position);
        if (end + 1) {
            if (end) {
                end = end - !(model.text.charCodeAt(end - 1) - 13);
            }
        } else {
            end = model.text.length;
        }
        return end;
    };

};
