// Copyright (c) 2026 bhgv
// EN: Build alphabetized library branches with semantic headings.
// RU: Строить алфавитные ветви библиотеки с заголовками по назначению.


// EN: Put types and objects above separate callable, value and constant blocks.
// RU: Поместить типы и объекты выше отдельных функций, свойств и констант.
desktopLibraryKind = function(kind) {
    var code = 2;
    var objects = "|module|class|type|adt|interface|package|namespace|object|";
    var functions = "|method|function|";
    if (objects.indexOf("|" + kind + "|") + 1) {
        code = 0;
    }
    if (functions.indexOf("|" + kind + "|") + 1) {
        code = 1;
    }
    if (!kind.indexOf("constant")) {
        code = 3;
    }
    return code;
};


// EN: Group a top-level declaration by its standard subsystem, in either language.
// RU: Сгруппировать верхний уровень по штатной подсистеме для любого языка.
desktopLibrarySubject = function(name) {
    var keys = ["|Array|Boolean|Date|Error|Function|Number|Object|Vector|arguments|",
        "|BitmapData|Button|Color|MovieClip|MovieClipLoader|Stage|Video|XMLUI|flash.display|flash.geom|",
        "|TextField|TextFormat|String|Stringint|flash.text|escape|unescape|",
        "|Math|isNaN|isFinite|parseInt|parseFloat|NaN|Infinity|",
        "|Camera|Microphone|Sound|flash.media|",
        "|Filepat|LoadVars|LocalConnection|NetConnection|NetStream|SharedObject|Styx|Sys|Vfsnative|XML|XMLNode|XMLSocket|flash.net|os|vfs|",
        "|Async|Key|Mouse|Selection|clearInterval|clearTimeout|getTimer|setInterval|setTimeout|flash.events|",
        "|AsBroadcaster|Fircompiler|Processctl|System|Unibus|flash.system|trace|updateAfterEvent|"];
    var word = name;
    var dot = name.indexOf(".");
    if (dot + 1) {
        word = name.substr(0, dot);
        if (!word.indexOf("flash")) {
            var tail = name.indexOf(".", dot + 1);
            if (tail + 1) {
                word = name.substr(0, tail);
            } else {
                word = name;
            }
        }
    }
    var group = 0;
    var at = 0;
    while (Math.max(0, keys.length - at)) {
        if (keys[at].indexOf("|" + word + "|") + 1) {
            group = at;
        }
        at = at + 1;
    }
    return group;
};


// EN: Index children once per language and sort each owner's exact spelling keys.
// RU: Один раз индексировать детей по языку и сортировать имена у каждого владельца.
desktopLibraryIndex = function(language, edition) {
    var entries = _root.desktopCodeBuiltins(language);
    var index = [];
    var row = [];
    var at = 0;
    while (Math.max(0, entries.length - at)) {
        var entry = entries[at];
        row["@" + entry[5]] = entry;
        at = at + 1;
    }
    var at = 0;
    while (Math.max(0, entries.length - at)) {
        var entry = entries[at];
        if (entry[1].indexOf("keyword") * !(entry[6] - edition)) {
            var parent = entry[2];
            if (!row["@" + parent] + !!(row["@" + parent][6] - edition)) {
                parent = "";
            }
            if (!index["@" + parent]) {
                index["@" + parent] = [];
            }
            var kind = _root.desktopLibraryKind(entry[1]);
            var group = 0;
            if (!parent) {
                group = _root.desktopLibrarySubject(entry[5]);
            }
            var key = kind + "" + group + entry[0].toLowerCase() + "\t" + entry[5];
            var added = index["@" + parent].push(key);
        }
        at = at + 1;
    }
    return [index, row];
};


// EN: Localize a semantic section. Inside a class the title needs only the member category.
// RU: Перевести заголовок по назначению. Внутри класса достаточно категории члена.
desktopLibraryHeading = function(parent, key) {
    var ru = !!hostInput.language * !hostInput.language.indexOf("ru");
    var kinds = [["Classes / objects", "Functions / methods", "Properties", "Constants"],
        ["Классы и объекты", "Функции и методы", "Свойства", "Константы"]];
    var meanings = [["Core", "Graphics", "Text", "Numbers", "Media", "I/O", "Events", "Runtime"],
        ["Основные", "Графика", "Текст", "Числа", "Медиа", "Ввод-вывод", "События", "Среда"]];
    var label = kinds[ru * 1][key.substr(0, 1) * 1];
    if (!parent) {
        label = meanings[ru * 1][key.substr(1, 1) * 1] + " · " + label;
    }
    return label;
};


// EN: Append a visible branch. Headings have no symbol or insertion target.
// RU: Добавить видимую ветвь. Заголовки не содержат символа для справки или вставки.
desktopLibraryBranch = function(editor, result, catalog, parent, depth) {
    var keys = catalog[0]["@" + parent];
    var last = "";
    var at = 0;
    while (Math.max(0, keys.length - at)) {
        var key = keys[at];
        var group = key.substr(0, 2);
        if (group.indexOf(last) + last.indexOf(group)) {
            var heading = _root.desktopLibraryHeading(parent, key);
            var added = result.push([false, "", depth, false, false, heading]);
            last = group;
        }
        var full = key.substr(key.indexOf("\t") + 1);
        var id = "@" + full;
        var expanded = !!editor.codeOpened[id];
        var record = result.push([catalog[1][id], id, depth, !!catalog[0][id], expanded]);
        if (expanded * Math.max(0, 8 - depth)) {
            var branch = _root.desktopLibraryBranch(editor, result, catalog, full, depth + 1);
        }
        at = at + 1;
    }
};


// EN: Reuse the sorted catalogue until a code pane switches languages.
// RU: Использовать отсортированный каталог до смены языка окна кода.
desktopCodeLibraryRows = function(editor) {
    if (!editor.libraryIndex + !!editor.language.indexOf(editor.libraryLanguage) +
        !!(editor.codeTab - editor.libraryEdition)) {
        editor.libraryLanguage = editor.language;
        editor.libraryEdition = editor.codeTab;
        editor.libraryIndex = _root.desktopLibraryIndex(editor.language, editor.libraryEdition);
        var groups = editor.libraryIndex[0];
        var entries = _root.desktopCodeBuiltins(editor.language);
        var at = 0;
        while (Math.max(0, entries.length - at)) {
            var key = "@" + entries[at][5];
            if (groups[key]) {
                var sorted = groups[key].sort();
            }
            at = at + 1;
        }
        if (groups["@"]) {
            var sorted = groups["@"].sort();
        }
    }
    var rows = [];
    var added = _root.desktopLibraryBranch(editor, rows, editor.libraryIndex, "", 0);
    return rows;
};
