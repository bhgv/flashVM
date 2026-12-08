// Copyright (c) 2026 bhgv
// EN: Index copied values for the shared symbol finder.
// RU: Индексировать скопированные значения для общего поиска символов.


// EN: Build qualified suggestions once per immutable stop and draw the Watch search.
// RU: Собрать подсказки с полными именами один раз на снимок и нарисовать поиск Watch.
paintDesktopWatchSearch = function(watch, canvas, width, y, height) {
    var search = watch.search;
    if (!search) {
        search = _root.makeDesktopSymbolSearch(watch, [], _root.refreshDesktopWatch, _root.revealDesktopWatchPath);
        watch.search = search;
    }
    if (search.serial != watch.serial) {
        search.serial = watch.serial;
        search.entries = [];
        var at = 0;
        while (at < watch.pathOrder.length) {
            var path = watch.pathOrder[at];
            var info = watch.paths[path];
            var indexed = search.entries.push([info[1], path, info[0][4]]);
            at = at + 1;
        }
    }
    return _root.paintDesktopSymbolSearch(search, canvas, 6, width, y, height, "Find value");
};
