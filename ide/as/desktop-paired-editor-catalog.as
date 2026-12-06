// Copyright (c) 2026 bhgv
// EN: Read external declaration metadata for the active language.
// RU: Читать объявления из файлов справки для активного языка.


// EN: Decode the selected profile once. Each row has a name, kind, owner,
// signature, summary and fully qualified name.
// RU: Декодировать профиль единожды. Строка содержит имя, вид, владельца,
// сигнатуру, краткую справку и полное имя.
desktopCodeBuiltins = function(language) {
    var cache = desktopCodeCatalogs[language];
    if (!cache) {
        cache = [];
        cache.names = [];
        var metadata = _root.loadDesktopCodeMetadata();
        var bundled = _root.readDesktopCodeDeclarations(cache, language);
        if (!language.indexOf("as1") + !language.indexOf("as2")) {
            var installed = _root.readDesktopCodeExports(cache, language);
        }
        desktopCodeCatalogs[language] = cache;
    }
    return cache;
};


// EN: Copy bundled declarations for one language into the shared vector and name index.
// RU: Скопировать объявления одного языка в общий список и индекс имён.
readDesktopCodeDeclarations = function(cache, language) {
    var records = _root.desktopHelpRows("catalog/" + language + ".tsv");
    var names = cache.names;
    var at = 0;
    while (Math.max(0, records.length - at)) {
        var fields = records[at];
        if (!(fields.length - 9)) {
            var name = fields[0];
            var split = name.lastIndexOf(".");
            var source = [fields[5], fields[6], fields[7], fields[8]];
            var entry = [name.substr(split + 1), fields[1], name.substring(0, Math.max(0, split)),
                fields[2], fields[3], name, fields[4] * 1, source];
            var pushed = cache.push(entry);
            names["@" + name] = entry;
        }
        at = at + 1;
    }
};


// EN: Add actual native exports that have no static declaration.
// RU: Добавить зарегистрированные имена, не объявленные в поставляемом каталоге.
readDesktopCodeExports = function(cache, language) {
    var installed = hostInput.builtinCatalog.split("\n");
    var names = cache.names;
    var at = 0;
    while (Math.max(0, installed.length - at)) {
        var fields = installed[at].split("\t");
        var name = fields[0];
        var hidden = _root.desktopCodeLegacySpelling(name);
        if (!(fields.length - 2) * !names["@" + name] * !hidden) {
            var split = name.lastIndexOf(".");
            var edition = _root.desktopCodeEdition(language, name);
            var entry = [name.substr(split + 1), fields[1], name.substring(0, Math.max(0, split)),
                "", "", name, edition, ["", "", "", ""]];
            var pushed = cache.push(entry);
            names["@" + name] = entry;
        }
        at = at + 1;
    }
};


// EN: Look up a qualified entry in the same catalogue used for browsing and completion.
// RU: Найти полное имя в общем каталоге для просмотра и автодополнения.
desktopCodeBuiltinEntry = function(language, name) {
    var entries = _root.desktopCodeBuiltins(language);
    return entries.names["@" + name];
};


// EN: Classify live AVM1 names that have no static declaration.
// RU: Классифицировать живые имена AVM1, у которых нет статического объявления.
desktopCodeEdition = function(language, name) {
    var root = name.split(".")[0];
    var edition = 1;
    if ((desktopCodeExtensionRoots.indexOf("|" + root + "|") + 1) +
        (desktopCodeExtensionMembers.indexOf("|" + name + "|") + 1)) {
        edition = 2;
    }
    return edition;
};


// EN: Hide compatibility aliases in the catalog while old scripts retain their spelling.
// RU: Скрыть совместимые варианты имён в каталоге, сохранив их в старых скриптах.
desktopCodeLegacySpelling = function(name) {
    var packageName = name.split(".")[0];
    return !!((desktopCodeLegacyNames.indexOf("|" + name + "|") + 1) +
        !packageName.indexOf("styxrpc") + !packageName.indexOf("_limbo"));
};


// EN: Map a symbol category to the editor's visible color palette.
// RU: Поставить категории символа цвет отображения редактора.
desktopCodeKindColor = function(kind) {
    var containers = "|module|class|type|adt|interface|package|namespace|object|";
    var callables = "|function|method|";
    var values = "|constant|keyword|";
    var color = 2107702;
    if (containers.indexOf("|" + kind + "|") + 1) {
        color = 7742883;
    }
    if (callables.indexOf("|" + kind + "|") + 1) {
        color = 2563497;
    }
    if (values.indexOf("|" + kind + "|") + 1) {
        color = 9840911;
    }
    return color;
};
