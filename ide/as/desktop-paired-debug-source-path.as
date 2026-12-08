// Copyright (c) 2026 bhgv
// EN: Recover literal member paths at a source hit without evaluating guest expressions.
// RU: Восстанавливать пути из буквальных имён и индексов без вычисления в гостевой VM.


// EN: Cache lexical tokens for the current visible text and return the token at a UTF-16 hit.
// RU: Кэшировать токены видимого текста и найти токен по смещению UTF-16.
desktopDebugHitToken = function(editor, text, offset) {
    var cache = editor.debugHitTokens;
    if (!cache || cache[0] != text || cache[1] != editor.language) {
        var limbo = editor.language.indexOf("limbo") == 0;
        var tokens = _root.desktopCodeLex(text, limbo, _root.desktopCodeName, _root.desktopCodeQuoteEnd);
        cache = [text, editor.language, tokens];
        editor.debugHitTokens = cache;
    }
    var tokens = cache[2];
    var left = 0;
    var right = tokens.length;
    while (left < right) {
        var middle = Math.floor((left + right) / 2);
        if (tokens[middle][2] <= offset) {
            left = middle + 1;
        } else {
            right = middle;
        }
    }
    var index = left - 1;
    var token = tokens[index];
    if (token && !token[1] && offset == token[2]) {
        var preceding = tokens[index - 1];
        if (preceding && preceding[1] && preceding[2] + preceding[0].length == offset) {
            index = index - 1;
            token = preceding;
        }
    }
    if (!token || offset > token[2] + token[0].length) {
        index = 0 - 1;
    }
    return [tokens, index];
};


// EN: Admit one complete literal index. Numeric Flash table keys use "[n]" on the wire.
// RU: Принять один полный литеральный индекс. Ключи числовой таблицы Flash записаны как "[n]".
desktopDebugLiteralIndex = function(token) {
    var text = token[0];
    var result = false;
    if (token[1] == 3) {
        var valid = text.length <= 10 && (text.length == 1 || text.charAt(0) != "0");
        var at = 0;
        while (valid && at < text.length) {
            var code = text.charCodeAt(at);
            valid = code >= 48 && code <= 57;
            at = at + 1;
        }
        if (valid && text * 1 <= 4294967294.0) {
            result = ["[" + text + "]", "[" + text + "]"];
        }
    }
    if (token[1] == 2 && text.length >= 2 && text.charAt(0) == text.charAt(text.length - 1)) {
        var name = text.substring(1, text.length - 1);
        if (name.indexOf("\\") < 0 && name.indexOf("\n") < 0) {
            result = [name, "[" + text + "]"];
            var numeric = _root.desktopDebugLiteralIndex([name, 3]);
            if (numeric && name.length) {
                result[0] = numeric[0];
            }
        }
    }
    return result;
};


// EN: Return a root-to-hit path for names, dotted members and single literal brackets.
// RU: Вернуть путь от корня до указателя для имён, точек и одиночных литералов в скобках.
desktopDebugTokenPath = function(tokens, tail) {
    var parts = [];
    var labels = [];
    var at = tail;
    var rooted = false;
    while (at >= 0 && parts.length < 16 && !rooted) {
        var token = tokens[at];
        if (token[1] == 1) {
            var retained = parts.unshift(token[0]);
            var labeled = labels.unshift(token[0]);
            var previous = tokens[at - 1][0];
            if (previous == "." || previous == "->") {
                at = at - 2;
            } else {
                rooted = true;
            }
        } else {
            var literal = false;
            if (token[0] == "]" && tokens[at - 2][0] == "[") {
                literal = _root.desktopDebugLiteralIndex(tokens[at - 1]);
            }
            if (literal) {
                var retained = parts.unshift(literal[0]);
                var labeled = labels.unshift(literal[1]);
                at = at - 3;
            } else {
                at = 0 - 1;
            }
        }
    }
    var result = false;
    if (rooted) {
        result = [parts, labels];
    }
    return result;
};


// EN: Spell the receiver for declaration/help lookup, preserving bracket boundaries.
// RU: Записать владельца для поиска объявления и справки, сохранив границы скобок.
desktopDebugPathOwner = function(labels) {
    var owner = "";
    var at = 0;
    while (at + 1 < labels.length) {
        var part = labels[at];
        if (owner && part.charAt(0) != "[") {
            owner = owner + ".";
        }
        owner = owner + part;
        at = at + 1;
    }
    return owner;
};
