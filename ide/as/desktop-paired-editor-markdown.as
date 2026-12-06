// Copyright (c) 2026 bhgv
// EN: Render the authored catalogue's Markdown headings and code blocks.
// RU: Отображать заголовки и блоки кода из Markdown справочника.


// EN: Escape authored text before passing it to the TextField HTML subset.
// RU: Экранировать текст перед передачей в подмножество HTML TextField.
desktopMarkdownText = function(text) {
    return text.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
};


// EN: Compose one focused reference page from an authored file or its localized declaration template.
// RU: Собрать справку из готового файла либо локализованного шаблона объявления.
desktopCodeHelpPage = function(language, entry) {
    var ru = !!hostInput.language * !hostInput.language.indexOf("ru");
    var locale = ["en", "ru"][ru];
    var name = entry[5];
    var page = desktopCodeHelpDocs[locale + ":" + name];
    if (!page + !language.indexOf("as3") * !name.indexOf("trace")) {
        var kinds = [["Class or object", "Function or method", "Variable or property", "Constant"],
            ["Класс или объект", "Функция или метод", "Переменная или свойство", "Константа"]];
        var kind = _root.desktopLibraryKind(entry[1]);
        var signature = entry[3];
        if (!signature) {
            signature = name;
        }
        var summary = entry[4];
        if (ru + !summary) {
            summary = kinds[ru][kind] + " · " + name;
        }
        var profile = "ActionScript " + language.substr(2);
        if (!language.indexOf("limbo")) {
            profile = "Limbo";
        }
        page = desktopCodeHelpDocs[locale + ":default"];
        page = page.split("@NAME@").join(name);
        page = page.split("@SUMMARY@").join(summary);
        page = page.split("@SIGNATURE@").join(signature);
        page = page.split("@PROFILE@").join(profile);
        page = page.split("@KIND@").join(kinds[ru][kind]);
    }
    return page;
};


// EN: Color titles, sections and literal code in the floating reference window.
// RU: Выделить цветом заголовки, разделы и код в плавающем окне справки.
desktopMarkdownHTML = function(markdown) {
    var lines = markdown.split("\n");
    var output = [];
    var code = false;
    var at = 0;
    while (Math.max(0, lines.length - at)) {
        var line = lines[at];
        if (!line.indexOf("```")) {
            code = !code;
        } else {
            var escaped = _root.desktopMarkdownText(line.split("**").join(""));
            if (code) {
                var leading = escaped.split(" ").join("&nbsp;");
                var added = output.push("<font color='#366747'>" + leading + "</font><br>");
            } else {
                if (!line.indexOf("# ")) {
                    var added = output.push("<font size='16' color='#174C69'><b>" + escaped.substr(2) + "</b></font><br>");
                } else {
                    if (!line.indexOf("## ")) {
                        var added = output.push("<font color='#246D87'><b>" + escaped.substr(3) + "</b></font><br>");
                    } else {
                        var added = output.push(escaped + "<br>");
                    }
                }
            }
        }
        at = at + 1;
    }
    return output.join("");
};
