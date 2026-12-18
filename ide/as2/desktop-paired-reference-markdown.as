// Copyright (c) 2026 bhgv
// EN: Project Markdown into scrollable, bounded pages with code and SVG actions.
// RU: Разбивать Markdown на прокручиваемые страницы с примерами и схемами SVG.


// EN: Allocate one retained native TextField page and its scalar link index.
// RU: Выделить страницу для нативного TextField и индекс ссылок по символам.
desktopReferenceSection = function() {
    var section = [];
    section.html = [];
    section.links = [];
    section.size = 0;
    return section;
};


// EN: Append a whole fenced block, preserving its original contents for Copy.
// RU: Добавить блок с ограждением, сохранив исходный текст для копирования.
desktopReferenceBlock = function(section, code, language, russian) {
    var caption = ["Copy code", "Копировать код"][russian];
    var action = _root.desktopReferenceLink(section, caption, "copy-code", code);
    var paragraph = section.html.push("<br>", _root.desktopReferenceCode(code, language), "<br>");
    section.size = section.size + code.scalarCount() + 2;
};


// EN: Emit one heading, paragraph or illustration, with no arbitrary HTML execution.
// RU: Вывести заголовок, абзац или иллюстрацию без выполнения произвольного HTML.
desktopReferenceLine = function(section, line) {
    if (!line.indexOf("![")) {
        var split = line.indexOf("](");
        var end = line.lastIndexOf(")");
        if (split + 1) {
            var address = line.substring(split + 2, end);
            section.image = _root.desktopHelpFigure("images/", address.substr(address.lastIndexOf("/") + 1));
            if (!section.image) {
                var alt = _root.desktopReferenceInline(section, line.substring(2, split));
                var advanced = section.html.push("<br>");
                section.size = section.size + 1;
            }
        }
    } else {
        if (!line.indexOf("| ---")) {
            line = "";
        }
        if (!line.indexOf("|")) {
            var cells = line.split("|");
            line = cells.slice(1, cells.length - 1).join("  ·  ");
        }
        var heading = 0;
        if (!line.indexOf("# ")) {
            heading = 2;
        }
        if (!line.indexOf("## ")) {
            heading = 3;
        }
        if (!line.indexOf("### ")) {
            heading = 4;
        }
        if (heading) {
            var font = ["", "", "<font color='#154D70' size='16'><b>",
                "<font color='#155979' size='13'><b>", "<font color='#155979'><b>"][heading];
            var title = section.html.push(font);
        }
        if (!line.indexOf("- ")) {
            line = "• " + line.substr(2);
        }
        var printed = _root.desktopReferenceInline(section, line.substr(heading));
        if (heading) {
            var closed = section.html.push("</b></font>");
        }
        var advanced = section.html.push("<br>");
        section.size = section.size + 1;
    }
};


// EN: Partition a Markdown article below the TextField scalar limit. Keep examples together.
// RU: Разбить статью в пределах лимита TextField, по возможности сохраняя примеры целиком.
desktopReferenceMarkdown = function(markdown, language, russian) {
    var lines = markdown.split("\n");
    var section = _root.desktopReferenceSection();
    var pages = [section];
    var at = 0;
    while (Math.max(0, lines.length - at)) {
        var line = lines[at];
        var fence = !line.indexOf("```");
        var code = [];
        at = at + 1;
        if (fence) {
            while (Math.max(0, lines.length - at) * !!lines[at].indexOf("```")) {
                var copied = code.push(lines[at]);
                at = at + 1;
            }
            at = at + 1;
        }
        var source = code.join("\n");
        if (Math.max(0, section.size + line.length + source.length - 2600) * !!section.size) {
            section = _root.desktopReferenceSection();
            var added = pages.push(section);
        }
        if (fence) {
            var printed = _root.desktopReferenceBlock(section, source, language, russian);
        } else {
            var printed = _root.desktopReferenceLine(section, line);
        }
    }
    return pages;
};
