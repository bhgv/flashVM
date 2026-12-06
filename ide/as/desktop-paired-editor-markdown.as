// Copyright (c) 2026 bhgv
// EN: Resolve language-specific Markdown reference pages.
// RU: Выбирать страницы Markdown для языка программы и интерфейса.


// EN: Escape authored text before passing it to the TextField HTML subset.
// RU: Экранировать текст перед передачей в подмножество HTML TextField.
desktopMarkdownText = function(text) {
    return text.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
};


// EN: Compose one article from the authored page, provider contract or verified declaration.
// RU: Собрать статью из готовой страницы, контракта поставщика или проверенного объявления.
desktopCodeHelpPage = function(language, entry, ru) {
    var locale = ["en", "ru"][ru];
    var name = entry[5];
    var page = desktopCodeHelpDocs[locale + ":" + name];
    if (!language.indexOf("as3") * !name.indexOf("trace")) {
        page = "";
    }
    if (!page) {
        page = "# " + name + "\n\n";
        var summary = entry[4];
        if (!!summary * !ru * !!summary.indexOf("Declared in") * !!summary.indexOf("Standard class in")) {
            page = page + summary + "\n\n";
        }
        var source = entry[7][1];
        var signature = entry[3];
        if (!!signature * !!(signature.length - name.length)) {
            page = page + ["## Declaration", "## Объявление"][ru] + "\n\n";
            page = page + "```\n" + signature + "\n```\n\n";
        }
        page = page + _root.desktopReferenceAvailability(language, entry, ru);
        var ref = ["See the reference", "Открыть справочник"][ru];
        if (source) {
            if (!source.indexOf("https://")) {
                page = page + "[" + ["Original Flash dictionary", "Справочник Flash"][ru] + "](" + source + ")\n\n";
            } else {
                var leaf = source + ["", ".ru"][ru] + ".md";
                var document = desktopCodeHelpDocs["source:" + leaf];
                if (document) {
                    page = page + document.substr(document.indexOf("\n") + 1) + "\n\n";
                } else {
                    page = page + "[" + ref + "](" + leaf + ")\n\n";
                }
            }
        }
        if (entry[2]) {
            page = page + "[" + entry[2] + "](" + entry[2] + ".md)\n\n";
        }
    }
    return page;
};


// EN: State the verified profile and the historical Flash version when known.
// RU: Указать проверенный профиль и историческую версию Flash, если она известна.
desktopReferenceAvailability = function(language, entry, ru) {
    var title = ["## Availability\n\n", "## Доступность\n\n"][ru];
    var text = "";
    if (!language.indexOf("limbo")) {
        text = ["Limbo · DisVM " + desktopCodeVersion + ". The module signature comes from the bundled interface.",
            "Limbo · DisVM " + desktopCodeVersion + ". Сигнатура взята из поставляемого интерфейса модуля."][ru];
    } else {
        if (!language.indexOf("as3")) {
            text = ["ActionScript 3 editing profile. The FlashVM AVM1 player runs AS1/AS2 bytecode.",
                "Профиль редактирования ActionScript 3. Плеер AVM1 FlashVM исполняет байткод AS1/AS2."][ru];
        } else {
            if (!(entry[6] - 2)) {
                text = ["FlashVM " + desktopCodeVersion + " extension.", "Расширение FlashVM " + desktopCodeVersion + "."][ru];
                var pair = "|os|vfs|styxRpc|styxTerminal|";
                if (pair.indexOf("|" + entry[5].split(".")[0] + "|") + 1) {
                    text = text + [" Requires the service of a mounted Styx session. The paired IDE uses DisVM.",
                        " Требуется служба смонтированной сессии Styx. Парная IDE использует DisVM."][ru];
                }
            } else {
                text = ["FlashVM " + desktopCodeVersion + " · AVM1 library.",
                    "FlashVM " + desktopCodeVersion + " · библиотека AVM1."][ru];
                if (entry[7][0]) {
                    text = ["Classic Flash Player, from ", "Классический Flash Player, с версии "][ru] + entry[7][0] +
                        ".\n\n" + text;
                }
            }
        }
    }
    return title + text + "\n\n";
};
