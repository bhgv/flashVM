// Copyright (c) 2026 bhgv
// EN: Tokenize editable source for declaration indexing, with original coordinates.
// RU: Разбивать редактируемый исходник для индекса объявлений, сохраняя координаты.


// EN: Classify identifier characters. A leading digit starts a numeric token.
// RU: Проверить символ идентификатора. Начальная цифра начинает число.
desktopCodeName = function(code, first) {
    var upper = Math.max(0, code - 64) * !Math.max(0, code - 90);
    var lower = Math.max(0, code - 96) * !Math.max(0, code - 122);
    var digit = Math.max(0, code - 47) * !Math.max(0, code - 57);
    return !!(upper + lower + digit * !first + !(code - 95) + !(code - 36) + Math.max(0, code - 127));
};


// EN: Scan a quoted token without crossing an unescaped line break (except Limbo raw strings).
// RU: Прочитать строку до неэкранированного перевода строки, кроме сырых строк Limbo.
desktopCodeQuoteEnd = function(source, at, quote) {
    var end = at + 1;
    var open = true;
    while (open * Math.max(0, source.length - end)) {
        var c = source.charCodeAt(end);
        if (!(c - 10) * !!(quote - 96)) {
            open = false;
        } else {
            end = end + 1;
            if (!(quote - c)) {
                open = false;
            }
            if (!(c - 92) * !!(quote - 96) * Math.max(0, source.length - end)) {
                end = end + 1;
            }
        }
    }
    return end;
};


// EN: Return tokens [spelling, class, UTF-16 offset, line, matching closing token].
// Skip comments, preserve literal tokens, and tolerate unfinished delimiters.
// RU: Вернуть токены [текст, класс, смещение UTF-16, строка, закрывающий токен].
// Пропустить комментарии, сохранить литералы, принять незакрытые разделители.
desktopCodeLex = function(source, limbo, name, quoted) {
    var tokens = [];
    var delimiters = [];
    var at = 0;
    var line = 1;
    var pairs = "|:=|->|::|==|";
    var starts = "({[";
    var ends = ")}]";
    while (Math.max(0, source.length - at) * Math.max(0, 90000 - tokens.length)) {
        var c = source.charCodeAt(at);
        var end = at + 1;
        var kind = 0;
        var skip = !Math.max(0, c - 32);
        var slash = 0;
        if (!(c - 47)) {
            slash = source.charCodeAt(at + 1);
        }
        if (limbo * !(c - 35) + !limbo * !(slash - 47)) {
            var newline = source.indexOf("\n", at);
            end = source.length;
            if (newline + 1) {
                end = newline;
            }
            skip = true;
        } else {
            if (!limbo * !(slash - 42)) {
                var close = source.indexOf("*/", at + 2);
                end = source.length;
                if (close + 1) {
                    end = close + 2;
                }
                skip = true;
            } else {
                if (!(c - 34) + !(c - 39) + limbo * !(c - 96)) {
                    kind = 2;
                    end = quoted(source, at, c);
                } else {
                    var identifier = name(c, true);
                    if (identifier + !Math.max(0, 48 - c) * !Math.max(0, c - 57)) {
                        kind = 3 - 2 * identifier;
                        while (Math.max(0, source.length - end) * name(source.charCodeAt(end), false)) {
                            end = end + 1;
                        }
                    } else {
                        var pair = source.substr(at, 2);
                        if (!(pair.length - 2) * (pairs.indexOf("|" + pair + "|") + 1)) {
                            end = end + 1;
                        }
                    }
                }
            }
        }
        var word = source.substring(at, end);
        if (!skip) {
            var token = [word, kind, at, line, 0 - 1];
            if (kind) {
                var count = tokens.push(token);
            } else {
                var opened = starts.indexOf(word);
                var closed = ends.indexOf(word);
                if (opened + 1) {
                    var pushed = delimiters.push([opened, tokens.length]);
                }
                if (!!delimiters.length * (closed + 1)) {
                    var last = delimiters[delimiters.length - 1];
                    if (!(last[0] - closed)) {
                        tokens[last[1]][4] = tokens.length;
                        token[4] = last[1];
                        var popped = delimiters.pop();
                    }
                }
                var count = tokens.push(token);
            }
        }
        if (word.indexOf("\n") + 1) {
            line = line + word.split("\n").length - 1;
        }
        at = end;
    }
    return tokens;
};
