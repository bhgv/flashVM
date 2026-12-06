// Copyright (c) 2026 bhgv
// EN: Resolve language-specific Markdown reference pages.
// RU: Выбирать страницы Markdown для языка программы и интерфейса.


// EN: Escape authored text before passing it to the TextField HTML subset.
// RU: Экранировать текст перед передачей в подмножество HTML TextField.
desktopMarkdownText = function(text) {
    return text.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
};


// EN: Use a common AS1/AS2 reference while keeping unrelated languages distinct.
// RU: Использовать общую справку AS1/AS2 и отдельные статьи других языков.
desktopReferenceProfile = function(language) {
    var profile = "avm1";
    if (!language.indexOf("limbo") + !language.indexOf("as3")) {
        profile = language;
    }
    return profile;
};


desktopReferenceLocale = function(language, ru) {
    return _root.desktopReferenceProfile(language) + "/" + ["en", "ru"][ru] + "/";
};


// EN: Reuse the paired session contract for aliases without their own article.
// RU: Использовать контракт парной сессии для имён без собственной статьи.
desktopReferenceArticle = function(locale, name, ru) {
    var page = _root.desktopHelpText("reference/" + locale + name + ".md");
    var owner = name.split(".")[0];
    var aliases = "|os|styxRpc|styxrpc|";
    if (!page * !locale.indexOf("avm1/") * (aliases.indexOf("|" + owner + "|") + 1)) {
        var target = "vfs" + name.substr(owner.length);
        var shared = _root.desktopHelpText("reference/" + locale + target + ".md");
        if (shared) {
            var link = "[" + target + "](" + target + ".md)";
            var label = ["In the paired player this name uses the same session API as ",
                "В парном плеере это имя использует тот же API сессии, что и "][ru];
            page = "# " + name + "\n\n" + label + link + ".\n\n" +
                shared.substr(shared.indexOf("\n") + 1);
        }
    }
    return page;
};


// EN: Compose one article from the authored page, provider contract or verified declaration.
// RU: Собрать статью из готовой страницы, контракта поставщика или проверенного объявления.
desktopCodeHelpPage = function(language, entry, ru) {
    var locale = _root.desktopReferenceLocale(language, ru);
    var name = entry[5];
    var page = _root.desktopReferenceArticle(locale, name, ru);
    if (!page) {
        page = "# " + name + "\n\n";
        if (!desktopCodeVersion) {
            page = page + _root.desktopHelpUnavailable(ru) + "\n\n";
        }
        var summary = entry[4];
        var details = _root.desktopHelpText("details/" + locale + name + ".md");
        var example = "";
        if (details) {
            var split = details.indexOf("\n\n");
            page = page + details.substr(0, split) + "\n\n";
            example = details.substr(split + 2);
            summary = "";
        }
        if (!!summary * !ru * !!summary.indexOf("Declared in") * !!summary.indexOf("Standard class in")) {
            page = page + summary + "\n\n";
        }
        var source = entry[7][1];
        var signature = entry[3];
        if (!!signature * !!(signature.length - name.length)) {
            page = page + ["## Declaration", "## Объявление"][ru] + "\n\n";
            page = page + "```\n" + signature + "\n```\n\n";
        }
        page = page + _root.desktopReferenceParameters(language, entry[7][3], ru);
        page = page + _root.desktopReferenceAvailability(language, entry, ru);
        page = page + example + "\n";
        if (source) {
            page = page + "[" + ["Original API reference", "Исходный справочник API"][ru] + "](" + source + ")\n\n";
        }
        var provider = entry[7][2];
        if (provider) {
            page = page + _root.desktopReferenceProvider(provider, ru);
        }
        if (entry[2]) {
            page = page + "[" + entry[2] + "](" + entry[2] + ".md)\n\n";
        }
    }
    return page;
};


// EN: Reuse the implementation contract, showing a link when only the English article is available.
// RU: Использовать контракт реализации, оставляя ссылку при наличии только английской статьи.
desktopReferenceProvider = function(provider, ru) {
    var leaf = provider + ["", ".ru"][ru] + ".md";
    var document = _root.desktopHelpText("guides/" + leaf);
    var section = ["## FlashVM implementation\n\n", "## Реализация FlashVM\n\n"][ru];
    if (!document) {
        leaf = provider + ".md";
    }
    var link = ["Implementation guide", "Руководство по реализации"][ru];
    section = section + "[" + link + "](" + leaf + ")\n\n";
    if (document) {
        section = section + document.substr(document.indexOf("\n") + 1) + "\n\n";
    }
    return section;
};


// EN: State the verified profile and the historical Flash version when known.
// RU: Указать проверенный профиль и историческую версию Flash, если она известна.
desktopReferenceAvailability = function(language, entry, ru) {
    var title = ["## Availability\n\n", "## Доступность\n\n"][ru];
    var text = "";
    if (!language.indexOf("limbo")) {
        text = ["Limbo · DisVM in the " + desktopCodeVersion + " package. The signature comes from the bundled interface.",
            "Limbo · DisVM в поставке " + desktopCodeVersion + ". Сигнатура взята из поставляемого интерфейса."][ru];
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
                    var first = entry[7][0];
                    var through = "";
                    if (!Math.max(0, parseFloat(first) - 8)) {
                        through = [" through 8 in the AVM1 reference range", " по 8 в диапазоне справочника AVM1"][ru];
                    }
                    text = ["Classic Flash Player, from ", "Классический Flash Player, с версии "][ru] +
                        first + through + ".\n\n" + text;
                }
            }
        }
    }
    return title + text + "\n\n";
};
