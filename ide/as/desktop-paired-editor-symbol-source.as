// Copyright (c) 2026 bhgv
// EN: Analyze copied editor and include contents in separate AS contexts.
// RU: Анализировать копии редактора и включаемых файлов в отдельных контекстах AS.


// EN: Parse one live snapshot. All functions are detached values with no UI references.
// RU: Разобрать снимок. Функции передаются отдельно и не содержат ссылок на интерфейс.
asinc function indexDesktopSource(source, language, frontend) {
    var analyze = frontend[0];
    var copy = frontend[4];
    return copy(analyze(source, language, frontend[1], frontend[2], frontend[3]), frontend[5]);
}


// EN: Read the first available path from VFS and return its path and detached index.
// Ordinary lookup or read failures return false so other includes can be indexed.
// RU: Прочитать первый доступный путь из VFS и вернуть путь и отдельный индекс.
// При сбое поиска или чтения вернуть false, чтобы обработать остальные включения.
asinc function indexDesktopInclude(paths, language, frontend) {
    var file = 0;
    var path = "";
    var status = 1;
    var text = false;
    while (file < paths.length && status == 1) {
        path = paths[file];
        var read = vfs.readText(path, 262144);
        status = read[0];
        text = read[1];
        file = file + 1;
    }
    var result = false;
    if (status == 0) {
        var analyze = frontend[0];
        var copy = frontend[4];
        // EN/RU: Worker results are scalars. / Результат потока имеет скалярный тип.
        result = path.length + ":" + path +
            copy(analyze(text, language, frontend[1], frontend[2], frontend[3]), frontend[5]);
    }
    return result;
}


// EN: Copy exactly the parser methods needed in each worker context.
// RU: Передать каждому контексту ровно те методы, которые нужны парсеру.
desktopCodeFrontend = function() {
    return [_root.desktopCodeIndex,
        [_root.desktopCodeLex, _root.desktopCodeName, _root.desktopCodeQuoteEnd],
        [_root.desktopCodeASDeclaration, _root.desktopCodeLimboDeclaration],
        [_root.desktopCodeTag, _root.desktopCodeScope, _root.desktopCodeArguments,
            _root.desktopCodeFunction, _root.desktopCodeASVariables, _root.desktopCodeASReference,
            _root.desktopCodeLimboTyped, _root.desktopCodeLimboNames],
        _root.desktopCodeEncodeIndex, _root.desktopCodeEncodeRows];
};


// EN: Canonicalize a VFS name relative to a document. An import uses the workspace root.
// RU: Нормализовать имя VFS относительно документа. Импорт берётся от корня проекта.
desktopCodeIncludePath = function(document, reference) {
    var path = reference[0];
    if (path.indexOf("/") != 0) {
        var folder = document.substr(0, document.lastIndexOf("/") + 1);
        if (reference[1]) {
            folder = "/";
        }
        path = folder + path;
    }
    var parts = path.split("/");
    var result = [];
    var at = 0;
    while (at < parts.length) {
        var item = parts[at];
        if (item == "..") {
            var previous = result.pop();
        } else {
            if (item.length && item != ".") {
                var added = result.push(item);
            }
        }
        at = at + 1;
    }
    return "/" + result.join("/");
};


// EN: Use the compiler's Limbo search order. The paired assets expose the
// same embedded SDK as a read-only VFS tree for the editor.
// RU: Использовать порядок поиска компилятора Limbo. VFS ресурсов IDE
// предоставляет редактору тот же встроенный SDK только для чтения.
desktopCodeIncludePaths = function(document, reference, language) {
    var sdk = "/include/limbo/";
    var bundled = "/ide-assets/limbo-sdk/";
    if (language == "limbo" && document.indexOf(bundled) == 0) {
        document = sdk + document.substr(bundled.length);
    }
    var primary = _root.desktopCodeIncludePath(document, reference);
    var paths = [primary];
    if (language == "limbo") {
        var logical = primary;
        if (reference[0].indexOf("/") != 0) {
            logical = _root.desktopCodeIncludePath(sdk, reference);
            if (logical != primary) {
                var searched = paths.push(logical);
            }
        }
        if (logical.indexOf(sdk) == 0) {
            var standard = paths.push(bundled + logical.substr(sdk.length));
        }
    }
    return paths;
};
