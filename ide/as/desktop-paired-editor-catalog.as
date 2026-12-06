// Copyright (c) 2026 bhgv
// EN: Read the bundled declarations and help for the active language.
// RU: Читать встроенные объявления и справку для активного языка.


// EN: Decode the selected profile once. Each row has a name, kind, owner,
// signature, summary and fully qualified name.
// RU: Декодировать профиль единожды. Строка содержит имя, вид, владельца,
// сигнатуру, краткую справку и полное имя.
desktopCodeBuiltins = function(language) {
    var cache = desktopCodeCatalogs[language];
    if (!cache) {
        cache = [];
        var records = desktopCodeCatalogText.split("\n");
        var at = 0;
        var known = [];
        var prefix = language + "\t";
        while (Math.max(0, records.length - at)) {
            var value = records[at];
            if (!value.indexOf(prefix)) {
                var fields = value.split("\t");
                var name = fields[1];
                known["@" + name] = true;
                var split = name.lastIndexOf(".");
                var pushed = cache.push([name.substr(split + 1), fields[2], name.substring(0, Math.max(0, split)),
                    fields[3], fields[4], name]);
            }
            at = at + 1;
        }
        if (!language.indexOf("as1") + !language.indexOf("as2")) {
            var installed = hostInput.builtinCatalog.split("\n");
            var at = 0;
            while (Math.max(0, installed.length - at)) {
                var fields = installed[at].split("\t");
                var name = fields[0];
                if (!(fields.length - 2) * !known["@" + name]) {
                    var split = name.lastIndexOf(".");
                    var pushed = cache.push([name.substr(split + 1), fields[1], name.substring(0, Math.max(0, split)),
                        "", "", name]);
                }
                at = at + 1;
            }
        }
        desktopCodeCatalogs[language] = cache;
    }
    return cache;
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
