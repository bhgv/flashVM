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
        while (Math.max(0, stoppedLine - line) * (stoppedAt + 1)) {
            var newline = source.indexOf("\n", stoppedAt);
            stoppedAt = newline + !!(newline + 1);
            line = line + 1;
        }
        while ((stoppedAt + 1) * Math.max(0, source.length - stoppedAt) *
            (whitespace.indexOf(source.substr(stoppedAt, 1)) + 1)) {
            stoppedAt = stoppedAt + 1;
        }
    }
    var at = 0;
    while (Math.max(0, tags.length - at)) {
        var row = tags[at];
        var local = !row[1].indexOf("variable") * !(row[1].length - 8) +
            !row[1].indexOf("parameter") * !(row[1].length - 9);
        var sameName = local * !row[0].indexOf(name) * !(row[0].length - name.length);
        if (sameName * !(stoppedAt + 1) * !row[2].indexOf(owner) * !(row[2].length - owner.length)) {
            binding = row;
            matches = matches + 1;
        }
        if (sameName * (stoppedAt + 1) * !Math.max(0, row[5] - stoppedAt) * Math.max(0, row[6] - stoppedAt)) {
            if (Math.max(0, row[5] - nearest)) {
                binding = row;
                nearest = row[5];
                matches = 1;
            } else {
                matches = matches + !(row[5] - nearest);
            }
        }
        at = at + 1;
    }
    if (!(matches - 1) * Math.max(0, 4096 - tags.length)) {
        if (!(action - 2)) {
            result = binding[4] + 1;
        } else {
            var lex = frontend[1][0];
            var tokens = lex(source, !language.indexOf("limbo"), frontend[1][1], frontend[1][2]);
            var first = 0;
            var start = Math.max(binding[4] + 1, binding[5]);
            var at = 0;
            while (!result * Math.max(0, tokens.length - at)) {
                var token = tokens[at];
                var previous = tokens[Math.max(0, at - 1)][0];
                var member = !previous.indexOf(".") + !previous.indexOf("->") + !previous.indexOf("::");
                if (!member * !(token[1] - 1) * !token[0].indexOf(name) * !(token[0].length - name.length) *
                    !Math.max(0, start - token[2]) * Math.max(0, binding[6] - token[2])) {
                    if (!first) {
                        first = token[2] + 1;
                    }
                    if (Math.max(0, token[2] - caret)) {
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
