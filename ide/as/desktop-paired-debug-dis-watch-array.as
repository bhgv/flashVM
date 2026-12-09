// Copyright (c) 2026 bhgv
// EN: Resolve a declared Dis array's visible bounds and pagination cursor.
// RU: Определять границы объявленного массива Dis и индекс постраничного чтения.


// EN: Read the capability and length from a declared, unambiguous array row.
// RU: Прочитать признак доступности и длину объявленного массива с однозначным путём.
desktopDisWatchArrayLength = function(watch, path) {
    var field = watch.paths[path][0];
    var length = 0;
    if (field && field[2] == "array" && field[4].indexOf("length ") == 0) {
        var parts = path.split("/");
        var at = 1;
        while (at < parts.length && parts[at].indexOf("2b") != 0) {
            at = at + 1;
        }
        if (at == parts.length) {
            length = field[4].substr(7) * 1;
        }
    }
    return length;
};


// EN: Begin after the contiguous indices already present in the copied graph.
// RU: Начать после непрерывного диапазона индексов, уже имеющихся в копии графа.
desktopDisWatchCursor = function(watch, id) {
    var cursor = watch.pageCursor[id] || 0;
    if (!cursor) {
        var fields = watch.parents[id];
        while (cursor < fields.length && fields[cursor][3] == "[" + cursor + "]") {
            cursor = cursor + 1;
        }
    }
    return cursor;
};


// EN: Treat the indices already visible in a short complete array as enumerated.
// RU: Считать видимые индексы короткого массива полным перечнем его полей.
desktopDisWatchArrayComplete = function(watch, id) {
    var member = watch.incoming[id][0];
    return member[2] == "array" && member[4].indexOf("length ") == 0 &&
        _root.desktopDisWatchCursor(watch, id) == member[4].substr(7) * 1;
};
