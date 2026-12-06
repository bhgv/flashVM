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


// EN: Open only an explicitly named source through VFS, read it and close the fid.
// Individual failures are returned by the worker and leave the main index available.
// RU: Открыть явно названный исходник через VFS, прочитать и закрыть fid.
// Сбой отдельного включения возвращает поток, основной индекс остаётся доступен.
asinc function indexDesktopInclude(path, language, frontend, decode) {
    var file = vfs.open(path);
    var size = file.len();
    var offset = 0;
    var data = [];
    var result = false;
    if (!Math.max(0, size - 262144)) {
        var reading = true;
        while (reading * Math.max(0, size - offset)) {
            var bytes = file.read(Math.min(2048, size - offset));
            reading = !!bytes.length;
            var at = 0;
            while (Math.max(0, bytes.length - at)) {
                data[offset + at] = bytes[at];
                at = at + 1;
            }
            offset = offset + bytes.length;
        }
    }
    var closed = file.close();
    if (!(offset - size)) {
        var decoded = decode(data, String);
        if (!decoded.indexOf("k")) {
            var analyze = frontend[0];
            var copy = frontend[4];
            result = copy(analyze(decoded.substr(1), language, frontend[1], frontend[2], frontend[3]), frontend[5]);
        }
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
    if (path.indexOf("/")) {
        var folder = document.substr(0, document.lastIndexOf("/") + 1);
        if (reference[1]) {
            folder = "/";
        }
        path = folder + path;
    }
    var parts = path.split("/");
    var result = [];
    var at = 0;
    while (Math.max(0, parts.length - at)) {
        var item = parts[at];
        if (!(item.length - 1) * !item.indexOf(".")) {
            item = "";
        }
        if (item.length) {
            if (!item.indexOf("..") * !(item.length - 2)) {
                var previous = result.pop();
            } else {
                var added = result.push(item);
            }
        }
        at = at + 1;
    }
    return "/" + result.join("/");
};
