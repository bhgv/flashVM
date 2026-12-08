// Copyright (c) 2026 bhgv
// EN: Search a frozen editor revision using the existing code index and lexer.
// RU: Искать по зафиксированной ревизии редактора штатными индексом и лексером.


// EN: Return one plus the declaration or next use offset. Zero means no
// reliable match. Ambiguous bindings are declined before scanning references.
// RU: Вернуть единицу плюс смещение объявления или следующего вхождения.
// Ноль означает отсутствие точного совпадения. Неоднозначные имена отклоняются.
asinc function findDesktopWatchUse(source, language, frontend, name, owner, action, caret, stoppedLine) {
    var analyze = frontend[0];
    var tags = analyze(source, language, frontend[1], frontend[2], frontend[3])[0];
    var binding = false;
    var matches = 0;
    var nearest = 0 - 1;
    var result = 0;
    var stoppedAt = 0 - 1;
    var line = 1;
    var whitespace = " \t";
    if (stoppedLine) {
        stoppedAt = 0;
        while (line < stoppedLine && stoppedAt >= 0) {
            var newline = source.indexOf("\n", stoppedAt);
            stoppedAt = newline;
            if (newline >= 0) {
                stoppedAt = newline + 1;
            }
            line = line + 1;
        }
        while (stoppedAt >= 0 && stoppedAt < source.length &&
            whitespace.indexOf(source.substr(stoppedAt, 1)) >= 0) {
            stoppedAt = stoppedAt + 1;
        }
    }
    var at = 0;
    while (at < tags.length) {
        var row = tags[at];
        var local = row[1] == "variable" || row[1] == "parameter";
        var sameName = local && row[0] == name;
        if (sameName && stoppedAt < 0 && row[2] == owner) {
            binding = row;
            matches = matches + 1;
        }
        if (sameName && stoppedAt >= 0 && row[5] <= stoppedAt && stoppedAt < row[6]) {
            if (row[5] > nearest) {
                binding = row;
                nearest = row[5];
                matches = 1;
            } else {
                if (row[5] == nearest) {
                    matches = matches + 1;
                }
            }
        }
        at = at + 1;
    }
    if (matches == 1 && tags.length < 4096) {
        if (action == 2) {
            result = binding[4] + 1;
        } else {
            var lex = frontend[1][0];
            var tokens = lex(source, language.indexOf("limbo") == 0, frontend[1][1], frontend[1][2]);
            var first = 0;
            var start = Math.max(binding[4] + 1, binding[5]);
            var at = 0;
            while (!result && at < tokens.length) {
                var token = tokens[at];
                var previous = tokens[Math.max(0, at - 1)][0];
                var member = previous.indexOf(".") == 0 || previous.indexOf("->") == 0 || previous.indexOf("::") == 0;
                if (!member && token[1] == 1 && token[0] == name &&
                    token[2] >= start && token[2] < binding[6]) {
                    if (!first) {
                        first = token[2] + 1;
                    }
                    if (token[2] > caret) {
                        result = token[2] + 1;
                    }
                }
                at = at + 1;
            }
            if (!result) {
                result = first;
            }
        }
    }
    return result;
}
