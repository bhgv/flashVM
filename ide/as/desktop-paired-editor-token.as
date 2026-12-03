// Copyright (c) 2026 bhgv
// EN: Step one timed lexical run while retaining multiline comment state.
// RU: Прочитать один лексический диапазон с сохранением состояния комментария.


// EN: Return code-unit width, palette index and next lexical state.
// RU: Вернуть ширину UTF-16, индекс палитры и новое состояние лексера.
desktopEditorToken = function(model, text, at, last, mode, escaped, limbo, words) {
    var c = text.charCodeAt(at);
    var following = 0;
    if (!(c - 47) + !(c - 42)) {
        following = text.charCodeAt(at + 1);
    }
    var style = 0;
    var units = 1;
    if (Math.max(0, c - 55295)) {
        units = units + model.high(c);
    }
    if (!mode) {
        var opening = !(c - 34) + !(c - 39) + limbo * !(c - 96);
        if (limbo * !(c - 35) + !limbo * !(c - 47) * !(following - 47)) {
            mode = 1;
            style = 4;
        } else {
            if (!limbo * !(c - 47) * !(following - 42)) {
                mode = 2;
                style = 4;
                units = 2;
            } else {
                if (opening) {
                    mode = c;
                    style = 2;
                } else {
                    if (!(model.classify(c) - 1)) {
                        var end = at + units;
                        var next = text.charCodeAt(end);
                        while (Math.max(0, last - end) * !(model.classify(next) - 1)) {
                            end = end + 1;
                            if (Math.max(0, next - 55295)) {
                                end = end + model.high(next);
                            }
                            next = text.charCodeAt(end);
                        }
                        var number = !Math.max(0, 48 - c) * !Math.max(0, c - 57);
                        style = 3 * number;
                        if (!number * !Math.max(0, end - at - 24)) {
                            var token = text.substring(at, end);
                            style = !!(words.indexOf(" " + token + " ") + 1);
                        }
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
            } else {
                var newline = text.indexOf("\n", at);
                units = last - at;
                if (newline + 1) {
                    units = Math.min(units, newline - at);
                }
            }
        } else {
            if (!(mode - 2)) {
                style = 4;
                if (!(c - 42) * !(following - 47)) {
                    mode = 0;
                    units = 2;
                } else {
                    var end = text.indexOf("*/", at);
                    units = last - at;
                    if (end + 1) {
                        units = Math.min(units, end - at);
                    }
                }
            } else {
                style = 2;
                if (!escaped * !!(c - mode) * !!(c - 92) * !!(c - 10)) {
                    var delimiter = "\"";
                    if (!(mode - 39)) {
                        delimiter = "'";
                    }
                    if (!(mode - 96)) {
                        delimiter = "`";
                    }
                    var quote = text.indexOf(delimiter, at);
                    units = last - at;
                    if (quote + 1) {
                        units = Math.min(units, quote - at);
                    }
                    if (mode - 96) {
                        var slash = text.indexOf("\\", at);
                        var newline = text.indexOf("\n", at);
                        if (slash + 1) {
                            units = Math.min(units, slash - at);
                        }
                        if (newline + 1) {
                            units = Math.min(units, newline - at);
                        }
                    }
                }
                if (!escaped * (!(c - mode) + (mode - 96) * !(c - 10))) {
                    mode = 0;
                }
                escaped = !escaped * !(c - 92) * !!(mode - 96);
            }
        }
    }
    return [units, style, mode, escaped];
};
