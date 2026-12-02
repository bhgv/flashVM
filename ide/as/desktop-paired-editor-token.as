// Copyright (c) 2026 bhgv
// EN: Step one timed lexical run while retaining multiline comment state.
// RU: Прочитать один лексический диапазон с сохранением состояния комментария.


// EN: Return code-unit width, palette index and next lexical state.
// RU: Вернуть ширину UTF-16, индекс палитры и новое состояние лексера.
desktopEditorToken = function(model, text, at, last, mode, escaped, limbo, words) {
    var c = text.charCodeAt(at);
    var pair = text.substr(at, 2);
    var style = 0;
    var units = 1 + model.high(c);
    if (!mode) {
        var opening = !(c - 34) + !(c - 39) + limbo * !(c - 96);
        if (limbo * !(c - 35) + !limbo * !pair.indexOf("//")) {
            mode = 1;
            style = 4;
        } else {
            if (!limbo * !pair.indexOf("/*")) {
                mode = 2;
                style = 4;
                units = 2;
            } else {
                if (opening) {
                    mode = c;
                    style = 2;
                } else {
                    if (!(model.wordClass(at) - 1)) {
                        var end = at + units;
                        while (Math.max(0, last - end) * !(model.wordClass(end) - 1)) {
                            end = end + 1 + model.high(text.charCodeAt(end));
                        }
                        var token = text.substring(at, end);
                        var number = !Math.max(0, 48 - c) * !Math.max(0, c - 57);
                        style = 3 * number + !number * !!(words.indexOf(" " + token + " ") + 1);
                        units = end - at;
                    }
                }
            }
        }
    } else {
        if (!(mode - 1)) {
            style = 4;
            if (!(c - 10)) {
                mode = 0;
                style = 0;
            }
        } else {
            if (!(mode - 2)) {
                style = 4;
                if (!pair.indexOf("*/")) {
                    mode = 0;
                    units = 2;
                }
            } else {
                style = 2;
                if (!escaped * (!(c - mode) + (mode - 96) * !(c - 10))) {
                    mode = 0;
                }
                escaped = !escaped * !(c - 92) * !!(mode - 96);
            }
        }
    }
    return [units, style, mode, escaped];
};
