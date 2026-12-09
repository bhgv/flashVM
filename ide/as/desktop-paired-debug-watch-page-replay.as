// Copyright (c) 2026 bhgv
// EN: Re-fetch saved Watch ranges after the next stopped source view is ready.
// RU: Дочитывать запомненные диапазоны после публикации следующей остановки.


// EN: Re-fetch previously read ranges by path after their new stop is indexed.
// RU: Перечитать прежние диапазоны по пути после индексации новой остановки.
refreshDesktopWatchPages = function(watch, begin) {
    if (begin) {
        watch.pageTodo = (watch.pageWants || []).slice();
    }
    if (!watch.disRoot) {
        var resumed = _root.resumeDesktopWatchWants(watch);
    }
};


// EN: Resume the next remembered path that still belongs to this task and scope.
// RU: Дочитать следующий сохранённый путь той же задачи и области.
resumeDesktopWatchWants = function(watch) {
    if (watch.ready && watch.stopToken && !watch.pagePending && watch.pageTodo.length) {
        var entry = watch.pageTodo.shift();
        var found = watch.paths[entry[2]];
        if (entry[0] == watch.taskId && found && found[2] == entry[1] &&
            _root.canReadDesktopWatchPage(watch, found[0][1], entry[2])) {
            var sent = _root.sendDesktopWatchPage(watch, found[0][1], entry[2], entry[3], 0);
        } else {
            var remaining = _root.refreshDesktopWatchPages(watch, false);
        }
    }
};


// EN: Merge the Dis ranges that arrived with the stop, establishing nested paths in order.
// RU: Добавить диапазоны Dis из снимка остановки, последовательно связывая вложенные пути.
acceptDesktopDisWatchReplay = function(watch, text) {
    var pages = text.split("\n");
    var index = 0;
    while (index < pages.length) {
        var line = pages[index];
        var tab = line.indexOf("\t");
        var header = line.substr(0, tab).split(" ");
        var path = watch.disRoot + "/" + header[0];
        var field = watch.paths[path][0];
        if (tab > 0 && header.length == 4 && field[2] == "array") {
            var start = header[1] * 1;
            var next = header[2] * 1;
            var gap = start > _root.desktopDisWatchCursor(watch, field[1]);
            var stored = _root.indexDesktopWatchPage(watch, field[1], next, header[3], line.substr(tab + 1));
            if (gap) {
                watch.pageInexact[field[1]] = true;
                watch.pageComplete[field[1]] = false;
            }
            var sampled = _root.sampleDesktopWatch(watch, true);
        }
        index = index + 1;
    }
};
