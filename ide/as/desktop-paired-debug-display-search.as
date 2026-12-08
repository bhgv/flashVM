// Copyright (c) 2026 bhgv
// EN: Find and reveal a display without leaving Watch.
// RU: Искать и показывать карточку, оставаясь во вкладке Watch.


// EN: Open the chosen value as a display, or focus exactly the pinned expression selected.
// RU: Открыть найденное значение карточкой или показать выбранное закрепление.
chooseDesktopWatchDisplaySearch = function(watch, choice) {
    watch.displaySearch.open = false;
    if (choice[1]) {
        var selected = _root.selectDesktopWatchPin(watch, choice[1]);
    } else {
        if (!_root.showDesktopWatchPin(watch, choice[0])) {
            watch.sourceNote = "Watch display limit reached";
        }
    }
};


// EN: Index pins first, including unavailable expressions, then other copied values by path and value.
// RU: Сначала индексировать закрепления, включая недоступные, затем копии по пути и значению.
indexDesktopWatchDisplaySearch = function(watch, search) {
    search.serial = watch.serial;
    search.pinsVersion = watch.pinsVersion;
    search.entries = [];
    var placed = [];
    var at = 0;
    while (at < watch.pinned.length) {
        var pin = watch.pinned[at];
        var path = pin[0];
        var info = watch.paths[path];
        var value = "";
        if (info && info[2] == pin[2]) {
            value = info[0][4];
            placed[path] = true;
        }
        var added = search.entries.push([pin[1], [path, pin], value]);
        at = at + 1;
    }
    var at = 0;
    while (at < watch.pathOrder.length) {
        var path = watch.pathOrder[at];
        if (!placed[path]) {
            var info = watch.paths[path];
            var indexed = search.entries.push([info[1], [path, false], info[0][4]]);
        }
        at = at + 1;
    }
};


// EN: Draw the magnifier in the toolbar and reserve height only for an open finder.
// RU: Нарисовать лупу в тулбаре и выделять высоту только раскрытому поиску.
paintDesktopWatchDisplaySearch = function(watch, canvas, bar, width, height) {
    var search = watch.displaySearch;
    if (!search) {
        search = _root.makeDesktopSymbolSearch(watch, [], _root.refreshDesktopWatch,
            _root.chooseDesktopWatchDisplaySearch);
        watch.displaySearch = search;
    }
    if (search.serial != watch.serial || search.pinsVersion != watch.pinsVersion) {
        var indexed = _root.indexDesktopWatchDisplaySearch(watch, search);
    }
    var icon = _root.paintDesktopSearchIcon(search, bar, 5, width - 22, 23);
    return _root.paintDesktopSymbolSearch(search, canvas, 6, width, 24, Math.max(43, height - 100), "", true);
};
