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

    // EN: Scan complete scalar edges from first to last with the incoming quote/comment state.
    // RU: Сканировать целые скаляры first..last с исходным состоянием кавычки/комментария.
    var scan = function(first, last, mode, escaped, paint) {
        var colors = "";
        var text = model.text;
        var at = first;
        while (Math.max(0, last - at)) {
            var next = token(model, text, at, last, mode, escaped, limbo, words);
            var units = next[0];
            var style = next[1];
            mode = next[2];
            escaped = next[3];
            if (paint) {
                var n = model.scalars(text, at, at + units);
                var ink = palette.charAt(style);
                while (n) {
                    colors = colors + ink;
                    n = n - 1;
                }
            }
            at = at + units;
        }
        return [mode, escaped, colors];
    };

    // EN: Reuse an unaffected checkpoint. Paint only the visible source interval.
    // RU: Использовать неизменную контрольную точку. Красить только видимый диапазон.
    return function(first, last) {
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
            var prior = scan(mark[0], first, mark[1], mark[2], false);
            if (Math.max(0, first - mark[0]) * Math.max(0, 256 - marks.length) * !(index - marks.length + 1)) {
                var remembered = marks.push([first, prior[0], prior[1]]);
            }
            var visible = scan(first, last, prior[0], prior[1], true);
            colors = visible[2];
        }
        model.changedAt = model.text.length;
        return colors;
    };
};
