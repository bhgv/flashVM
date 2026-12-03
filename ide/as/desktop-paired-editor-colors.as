// Copyright (c) 2026 bhgv
// EN: Classify visible source characters in the editor's AS worker.
// RU: Классифицировать видимые символы исходника в потоке редактора.


// EN: Preserve lexical state before the visible slice, including AS block comments.
// RU: Сохранять состояние лексера перед видимым срезом, включая блочные комментарии AS.
makeDesktopEditorColors = function(model, language, token) {
    var words = " adt alt array big break byte case chan con continue cyclic do else exit fn for hd if implement import include int len list load module nil of or pick raises real ref return self spawn string table tagof tl to type typeof while ";
    if (!language.indexOf("as")) {
        words = " asinc break case catch class const continue default delete do dynamic else extends false finally for function if implements import in instanceof interface new null package private protected public return static super switch this ";
        words = words + " throw true try typeof undefined use var void while with ";
    }
    var limbo = !language.indexOf("limbo");
    var marks = [[0, 0, 0]];
    var palette = "01234";
    var lines = [];

    // EN: Scan to last with the incoming quote/comment state. A matched
    // token boundary and unchanged suffix let a typed word retain later colors.
    // RU: Сканировать до last с исходным состоянием кавычки/комментария.
    // Совпавшее состояние на границе токена и прежний хвост сохраняют его цвета.
    var scan = function(text, last, mode, escaped, paint, cached) {
        var colors = [];
        var tokens = [];
        var prior = false;
        var shift = 0;
        if (paint * !!cached) {
            prior = cached[3];
            shift = cached[0].length - last;
        }
        var count = 0;
        var at = 0;
        while (Math.max(0, last - at)) {
            var reused = false;
            if (paint) {
                tokens[at] = [mode, escaped, count];
                if (prior) {
                    var old = at + shift;
                    var entry = prior[3][old];
                    if (!!entry * !(entry[0] - mode) * !(entry[1] - escaped)) {
                        var rest = cached[0].substr(old);
                        if (!(text.indexOf(rest, at) - at)) {
                            var kept = colors.push(prior[2].substr(entry[2]));
                            mode = prior[0];
                            escaped = prior[1];
                            at = last;
                            reused = true;
                        }
                    }
                }
            }
            if (!reused) {
                var next = token(model, text, at, last, mode, escaped, limbo, words);
                var units = next[0];
                mode = next[2];
                escaped = next[3];
                if (paint) {
                    var n = model.scalars(text, at, Math.min(last, at + units));
                    var ink = palette.charAt(next[1]);
                    var size = 1;
                    while (Math.max(0, n - size)) {
                        ink = ink + ink;
                        size = size + size;
                    }
                    var added = colors.push(ink.substr(0, n));
                    count = count + n;
                }
                at = at + units;
            }
        }
        return [mode, escaped, colors.join(""), tokens];
    };

    // EN: Reuse lines with unchanged text and incoming lexer state. The
    // first changed quote or comment invalidates later lines as needed.
    // RU: Использовать прежние строки при том же тексте и входном
    // состоянии лексера. Изменение кавычки или комментария обновит нужные строки.
    var paintLines = function(source, mode, escaped) {
        var parts = source.split("\n");
        var at = 0;
        var next = [];
        var colors = [];
        while (Math.max(0, parts.length - at)) {
            var text = parts[at];
            if (Math.max(0, parts.length - at - 1)) {
                text = text + "\n";
            }
            var cached = lines[at];
            var row = false;
            if (cached) {
                if (!(Math.abs(cached[1] - mode) + Math.abs(cached[2] - escaped) +
                    Math.abs(cached[0].length - text.length) + !!text.indexOf(cached[0]))) {
                    row = cached[3];
                }
            }
            if (!row) {
                row = scan(text, text.length, mode, escaped, true, cached);
            }
            var remembered = next.push([text, mode, escaped, row]);
            var appended = colors.push(row[2]);
            mode = row[0];
            escaped = row[1];
            at = at + 1;
        }
        lines = next;
        return colors.join("");
    };

    // EN: Reuse a checkpoint to recover lexical state at the viewport start.
    // RU: Восстановить состояние лексера у начала видимой области по контрольной точке.
    return function(first, text) {
        var colors = "";
        if (language) {
            var index = marks.length - 1;
            while (index * Math.max(0, marks[index][0] - model.changedAt)) {
                var stale = marks.pop();
                index = index - 1;
            }
            while (index * Math.max(0, marks[index][0] - first)) {
                index = index - 1;
            }
            var mark = marks[index];
            var prior = [mark[1], mark[2]];
            if (first - mark[0]) {
                var prefix = model.text.substring(mark[0], first + 1);
                prior = scan(prefix, first - mark[0], mark[1], mark[2], false);
            }
            if (Math.max(0, first - mark[0]) * Math.max(0, 256 - marks.length) * !(index - marks.length + 1)) {
                var remembered = marks.push([first, prior[0], prior[1]]);
            }
            colors = paintLines(text, prior[0], prior[1]);
        }
        model.changedAt = model.text.length;
        return colors;
    };
};
