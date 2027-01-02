// Copyright (c) 2026 bhgv
// EN: Apply an acknowledged Watch fragment and continue any requested range.
// RU: Применять подтверждённый фрагмент Watch и дочитывать запрошенный диапазон.


// EN: Merge an acknowledged page at this stop and preserve the previous stop for comparison.
// RU: Объединить подтверждённую страницу с текущей остановкой и сохранить предыдущую для сравнения.
recvDesktopWatchPage = function(watch, reply) {
    var tab = reply.indexOf("\t");
    var request = watch.pagePending;
    if (watch.ready && request && tab > request[0].length && reply.indexOf(request[0] + " ") == 0) {
        var header = reply.substring(request[0].length + 1, tab).split(" ");
        watch.pagePending = false;
        var next = header[0] * 1;
        var id = request[1];
        var limit = 65536;
        if (watch.disRoot) {
            limit = _root.desktopDisWatchArrayLength(watch, request[2]);
        }
        if (header.length == 2 && (header[1] == "0" || header[1] == "1") &&
            (next == 0 || (next > request[3] && next < limit))) {
            var merged = _root.mergeDesktopWatchPage(watch, request, next, header[1], reply.substr(tab + 1));
        } else {
            watch.pageNote = reply.substr(tab + 1, 80) || "Fields are unavailable at this stop";
            var remaining = _root.refreshDesktopWatchPages(watch, false);
        }
        var drawn = _root.refreshDesktopWatch(watch);
    }
};


// EN: Index one admitted fragment and compare its newly copied values.
// RU: Добавить подтверждённый фрагмент и сравнить полученные значения.
mergeDesktopWatchPage = function(watch, request, next, exact, rows) {
    var added = _root.indexDesktopWatchPage(watch, request[1], next, exact, rows);
    var sampled = _root.sampleDesktopWatch(watch, true);
    var advanced = _root.advanceDesktopWatchPage(watch, request, next, added);
};


// EN: Index a copied fragment in the current array or Flash object's local graph.
// RU: Добавить полученный фрагмент в локальный граф массива или объекта Flash.
indexDesktopWatchPage = function(watch, id, next, exact, rows) {
    var root = false;
    if (watch.disRoot) {
        root = id;
    }
    var added = _root.desktopWatchAddRows(watch, rows, true, root);
    watch.pageRows = watch.pageRows + added;
    watch.pageCursor[id] = next;
    watch.pageDone[id] = !next;
    watch.pageInexact[id] = watch.pageInexact[id] || exact == "0";
    watch.pageComplete[id] = !next && !watch.pageInexact[id];
    watch.pageNote = "";
    return added;
};


// EN: Keep replay on the same stop after yielding to the ordinary view loop.
// RU: Продолжить дочитывание той же остановки после возврата в цикл просмотра.
advanceDesktopWatchPage = function(watch, request, next, added) {
    var id = request[1];
    var path = request[2];
    var goal = request[4];
    if (next && ((goal && next < goal) || (!goal && !added && request[5] < 8)) &&
        _root.canReadDesktopWatchPage(watch, id, path)) {
        var pending = [watch, request, next, watch.stopToken];
        var timer = setTimeout(function() {
            var sent = _root.resumeDesktopWatchPage(pending);
        }, 1);
    } else {
        var remembered = _root.rememberDesktopWatchPage(watch, request, next);
        var remaining = _root.refreshDesktopWatchPages(watch, false);
    }
};


// EN: Recheck a scheduled continuation against the view's current stop and cursor.
// RU: Сверить отложенное дочитывание с текущей остановкой и индексом.
resumeDesktopWatchPage = function(pending) {
    var watch = pending[0];
    var request = pending[1];
    var id = request[1];
    if (watch.ready && watch.pageCursor[id] == pending[2] && !watch.pagePending && watch.stopToken == pending[3]) {
        var sent = _root.sendDesktopWatchPage(watch, id, request[2], request[4], request[5] + 1);
    }
};


// EN: Use a single Watch deadline; transport and local guest replies wake the owner.
// RU: Назначить один срок Watch; ответы транспорта и гостя пробуждают владельца.
desktopWatchPageDelay = function(delay) {
    var watch = desktopWatch;
    var request = watch.pagePending;
    if (request) {
        var remaining = request[6] - getTimer();
        if (remaining > 0) {
            if (delay < 0 || delay > remaining) {
                delay = remaining;
            }
        } else {
            watch.pagePending = false;
            watch.pageNote = "The Watch page request timed out";
            var painted = _root.refreshDesktopWatch(watch);
        }
    }
    return delay;
};
