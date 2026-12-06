// Copyright (c) 2026 bhgv
// EN: Render inline reference markup and map link labels to displayed scalar offsets.
// RU: Отображать строчную разметку и сопоставлять ссылкам границы отображаемых символов.


// EN: Append a visible link, retaining its destination independently of the TextField.
// RU: Добавить видимую ссылку и сохранить её цель независимо от TextField.
desktopReferenceLink = function(section, label, target, payload) {
    var length = label.scalarCount();
    var index = section.links.push([section.size, section.size + length, target, payload]);
    var shown = section.html.push("<font color='#176C94'><u>" + _root.desktopMarkdownText(label) + "</u></font>");
    section.size = section.size + length;
};


// EN: Match the closing parenthesis of a Markdown destination, including URL anchors with parentheses.
// RU: Найти конец адреса Markdown, включая якоря URL со скобками.
desktopReferenceLinkEnd = function(line, start) {
    var at = start;
    var depth = 1;
    while (depth * Math.max(0, line.length - at)) {
        var c = line.charCodeAt(at);
        depth = depth + !(c - 40) - !(c - 41);
        at = at + 1;
    }
    return (at - 1) * !depth - !!depth;
};


// EN: Append escaped inline text and record every Markdown link's visible range.
// RU: Добавить экранированный текст и записать видимый диапазон каждой ссылки Markdown.
desktopReferenceInline = function(section, line) {
    var at = 0;
    var begin = line.indexOf("[", at);
    while (begin + 1) {
        var divider = line.indexOf("](", begin + 1);
        var end = 0 - 1;
        if (divider + 1) {
            end = _root.desktopReferenceLinkEnd(line, divider + 2);
        }
        if (end + 1) {
            var plain = line.substring(at, begin).split("**").join("").split("`").join("");
            var added = section.html.push(_root.desktopMarkdownText(plain));
            section.size = section.size + plain.scalarCount();
            var label = line.substring(begin + 1, divider).split("`").join("");
            var reference = _root.desktopReferenceLink(section, label, line.substring(divider + 2, end), false);
            at = end + 1;
            begin = line.indexOf("[", at);
        } else {
            begin = 0 - 1;
        }
    }
    var plain = line.substr(at).split("**").join("").split("`").join("");
    var added = section.html.push(_root.desktopMarkdownText(plain));
    section.size = section.size + plain.scalarCount();
};
