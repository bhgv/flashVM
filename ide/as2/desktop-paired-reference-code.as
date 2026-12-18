// Copyright (c) 2026 bhgv
// EN: Apply source lexer colors to reference examples without altering copied text.
// RU: Применять цвета лексера к примерам справки, сохраняя исходник для копирования.


// EN: Escape code and preserve indentation and line breaks in the native HTML subset.
// RU: Экранировать код, сохранить отступы и переносы в подмножестве HTML.
desktopReferenceCodeText = function(text) {
    return _root.desktopMarkdownText(text).split(" ").join("&nbsp;").split("\n").join("<br>");
};


// EN: Return colored reference HTML for a source block in the indicated editor language.
// RU: Вернуть раскрашенный HTML для исходника на указанном языке редактора.
desktopReferenceCode = function(source, language) {
    var tokens = _root.desktopCodeLex(source, !language.indexOf("limbo"),
        _root.desktopCodeName, _root.desktopCodeQuoteEnd);
    var keywords = " adt alt array asinc break byte case chan class con const continue do else extends " +
        "false fn for function if implement import in include int load module new nil null of pick private " +
        "public ref return self spawn static string switch this throw true try undefined var void while ";
    var colors = ["#173344", "#24538D", "#804625", "#785395"];
    var parts = [];
    var end = 0;
    var at = 0;
    while (Math.max(0, tokens.length - at)) {
        var token = tokens[at];
        var start = token[2];
        if (Math.max(0, start - end)) {
            var gap = source.substring(end, start);
            var copied = parts.push("<font color='#526D57'>" + _root.desktopReferenceCodeText(gap) + "</font>");
        }
        var ink = token[1];
        if (!(ink - 1) * !(keywords.indexOf(" " + token[0] + " ") + 1)) {
            ink = 0;
        }
        var printed = parts.push("<font color='" + colors[ink] + "'>" +
            _root.desktopReferenceCodeText(token[0]) + "</font>");
        end = start + token[0].length;
        at = at + 1;
    }
    if (Math.max(0, source.length - end)) {
        var copied = parts.push("<font color='#526D57'>" +
            _root.desktopReferenceCodeText(source.substr(end)) + "</font>");
    }
    return parts.join("");
};
