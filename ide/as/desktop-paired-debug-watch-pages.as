// Copyright (c) 2026 bhgv
// EN: Request and merge own fields of the exact stopped Flash object.
// RU: Запрашивать и добавлять собственные поля объекта на точной остановке Flash.


// EN: Reset stop-local cursors and preserve expressions requested by the user.
// RU: Сбросить позиции остановки и сохранить выражения, запрошенные пользователем.
beginDesktopWatchPages = function(watch, stop) {
    var same = !!stop && watch.stopToken == stop;
    if (!same) {
        watch.stopToken = stop;
        watch.pagePending = false;
        watch.pageCursor = [];
        watch.pageDone = [];
        watch.pageInexact = [];
        watch.pageComplete = [];
        watch.pageTodo = [];
        watch.pageRows = 0;
        watch.pageNote = "";
    }
    return same;
};


// EN: A complete member index may come from the initial graph or its pages.
// RU: Полный список полей может поступить в исходном графе или в страницах.
desktopWatchMembersComplete = function(watch, id) {
    var ordinal = id.substr(1) * 1;
    return id.charAt(0) == "o" && (!!watch.pageComplete[id] ||
        (ordinal >= 1 && ordinal <= 16 && (watch.completeMask & (1 << (ordinal - 1)))));
};


// EN: Offer paging only for a live, copied object with additional readable slots.
// RU: Предложить страницы только для живого объекта с непрочитанными полями.
canReadDesktopWatchPage = function(watch, id) {
    var supported = watch.localEditor || desktopAttachedFlash || watch.avm1;
    return supported && watch.ready && watch.stopToken && !watch.pagePending && watch.pageRows < 512 &&
        id.charAt(0) == "o" && !watch.pageDone[id] && !_root.desktopWatchMembersComplete(watch, id);
};


// EN: Send the same coordinate to the local owner or the attached debugger channel.
// RU: Отправить те же координаты локальному владельцу или в канал подключённого отладчика.
sendDesktopWatchPage = function(watch, id, path, goal, skipped) {
    if (_root.canReadDesktopWatchPage(watch, id)) {
        var cursor = watch.pageCursor[id] || 0;
        var query = (watch.taskId || "0") + " " + watch.stopToken + " " + id.substr(1) + " " + cursor;
        watch.pagePending = [query, id, path, cursor, goal, skipped];
        watch.pageNote = "Reading fields…";
        if (watch.localEditor) {
            var reply = watch.localEditor.sceneMovie.watchPage(query);
            if (!reply) {
                reply = query + " 0 -1\t";
            }
            var received = _root.recvDesktopWatchPage(watch, reply);
        } else {
            var sent = desktopChromeCommands.push([1, 58, query]);
        }
    }
};


// EN: Read the next unseen fields and remember their source path across stops.
// RU: Прочитать следующие поля и запомнить их путь между остановками.
readDesktopWatchPage = function(watch, row) {
    var path = row[1];
    watch.open[path] = true;
    var sent = _root.sendDesktopWatchPage(watch, row[0][1], path, 0, 0);
};


// EN: Retain a bounded set of requested extents by task and variable scope.
// RU: Хранить ограниченный набор прочитанных диапазонов по потоку и области.
rememberDesktopWatchPage = function(watch, request, next) {
    var path = request[2];
    var scope = watch.paths[path][2];
    if (scope && !request[4]) {
        var entries = watch.pageWants || [];
        var index = 0;
        while (index < entries.length && (entries[index][0] != watch.taskId ||
            entries[index][1] != scope || entries[index][2] != path)) {
            index = index + 1;
        }
        entries[index] = [watch.taskId, scope, path, next || 65536];
        if (entries.length > 8) {
            var retired = entries.shift();
        }
        watch.pageWants = entries;
    }
};


// EN: Re-fetch previously read ranges by path after their new stop is indexed.
// RU: Перечитать прежние диапазоны по пути после индексации новой остановки.
refreshDesktopWatchPages = function(watch, begin) {
    if (begin) {
        watch.pageTodo = (watch.pageWants || []).slice();
    }
    if (watch.ready && watch.stopToken && !watch.pagePending && watch.pageTodo.length) {
        var entry = watch.pageTodo.shift();
        var found = watch.paths[entry[2]];
        if (entry[0] == watch.taskId && found && found[2] == entry[1] &&
            _root.canReadDesktopWatchPage(watch, found[0][1])) {
            var sent = _root.sendDesktopWatchPage(watch, found[0][1], entry[2], entry[3], 0);
        } else {
            var remaining = _root.refreshDesktopWatchPages(watch, false);
        }
    }
};


// EN: Merge an acknowledged page at this stop and preserve the previous stop for comparison.
// RU: Объединить подтверждённую страницу с текущей остановкой и сохранить предыдущую для сравнения.
recvDesktopWatchPage = function(watch, reply) {
    var tab = reply.indexOf("\t");
    var header = reply.substr(0, tab).split(" ");
    var request = watch.pagePending;
    if (watch.ready && request && tab > 0 && header.length == 6 && header.slice(0, 4).join(" ") == request[0]) {
        watch.pagePending = false;
        var next = header[4] * 1;
        var id = request[1];
        if ((header[5] == "0" || header[5] == "1") && (next == 0 || (next > request[3] && next < 65536))) {
            var added = _root.desktopWatchAddRows(watch, reply.substr(tab + 1), true);
            watch.pageRows = watch.pageRows + added;
            watch.pageCursor[id] = next;
            watch.pageDone[id] = !next;
            watch.pageInexact[id] = watch.pageInexact[id] || header[5] == "0";
            watch.pageComplete[id] = !next && !watch.pageInexact[id];
            watch.pageNote = "";
            var sampled = _root.sampleDesktopWatch(watch, true);
            var goal = request[4];
            if (next && ((goal && next < goal) || (!goal && !added && request[5] < 8)) &&
                _root.canReadDesktopWatchPage(watch, id)) {
                setTimeout(function() {
                    if (watch.ready && watch.pageCursor[id] == next && watch.pagePending == false &&
                        watch.stopToken == header[1]) {
                        var sent = _root.sendDesktopWatchPage(watch, id, request[2], goal, request[5] + 1);
                    }
                }, 1);
            } else {
                var remembered = _root.rememberDesktopWatchPage(watch, request, next);
                var remaining = _root.refreshDesktopWatchPages(watch, false);
            }
        } else {
            watch.pageNote = "Fields are unavailable at this stop";
        }
        var drawn = _root.refreshDesktopWatch(watch);
    }
};
