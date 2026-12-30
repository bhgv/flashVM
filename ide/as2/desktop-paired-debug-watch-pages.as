// Copyright (c) 2026 bhgv
// EN: Request and merge fields of the exact stopped Flash object or Dis array.
// RU: Запрашивать и добавлять поля объекта Flash или массива Dis на точной остановке.


// EN: Reset stop-local cursors and preserve expressions requested by the user.
// RU: Сбросить позиции остановки и сохранить выражения, запрошенные пользователем.
beginDesktopWatchPages = function(watch, stop, replace) {
    var same = !!stop && watch.stopToken == stop;
    if (!same || replace) {
        watch.stopToken = stop;
        watch.pagePending = false;
        watch.pageCursor = [];
        watch.pageDone = [];
        watch.pageInexact = [];
        watch.pageComplete = [];
        watch.pageTodo = [];
        watch.pageRows = 0;
        watch.pageIdentity = 1000;
        watch.pageNote = "";
    }
    return same;
};


// EN: A complete member index may come from the initial graph or its pages.
// RU: Полный список полей может поступить в исходном графе или в страницах.
desktopWatchMembersComplete = function(watch, id) {
    var ordinal = id.substr(1) * 1;
    var array = watch.disRoot && _root.desktopDisWatchArrayComplete(watch, id);
    return id.charAt(0) == "o" && (array || !!watch.pageComplete[id] ||
        (ordinal >= 1 && ordinal <= 16 && (watch.completeMask & (1 << (ordinal - 1)))));
};


// EN: Offer paging only for a live, copied object with additional readable slots.
// RU: Предложить страницы только для живого объекта с непрочитанными полями.
canReadDesktopWatchPage = function(watch, id, path) {
    var supported = watch.localEditor || desktopAttachedFlash || watch.avm1;
    if (watch.disRoot) {
        supported = _root.desktopDisWatchArrayLength(watch, path) > _root.desktopDisWatchCursor(watch, id);
    }
    return supported && watch.ready && watch.stopToken && !watch.pagePending && watch.pageRows < 512 &&
        id.charAt(0) == "o" && !watch.pageDone[id] && !_root.desktopWatchMembersComplete(watch, id);
};


// EN: Send the same coordinate to the local owner or the attached debugger channel.
// RU: Отправить те же координаты локальному владельцу или в канал подключённого отладчика.
sendDesktopWatchPage = function(watch, id, path, goal, skipped) {
    if (_root.canReadDesktopWatchPage(watch, id, path)) {
        var cursor = watch.pageCursor[id] || 0;
        if (watch.disRoot) {
            cursor = _root.desktopDisWatchCursor(watch, id);
        }
        var query = (watch.taskId || "0") + " " + watch.stopToken + " " + id.substr(1) + " " + cursor;
        if (watch.disRoot) {
            query = query + " " + path.substr(watch.disRoot.length + 1);
        }
        watch.pagePending = [query, id, path, cursor, goal, skipped, getTimer() + 3000];
        watch.pageNote = "Reading fields…";
        if (watch.localEditor) {
            var requested = _root.pollDesktopMovieWatchPage(watch);
        } else {
            var sent = desktopChromeCommands.push([1, 58, query]);
        }
    }
};


// EN: Consume the exact outstanding page on this guest's normal polling turn.
// RU: Принять точную ожидающую страницу за обычный такт опроса этого гостя.
pollDesktopMovieWatchPage = function(watch) {
    var pending = watch.pagePending;
    if (pending && watch.localEditor.sceneMovie) {
        var reply = watch.localEditor.sceneMovie.pollWatchPage(pending[0]);
        if (reply == true) {
            var awake = _root.wakeDesktopSVGDebug(watch.localEditor);
        } else {
            if (!reply) {
                reply = pending[0] + " 0 -1\t";
            }
            var received = _root.recvDesktopWatchPage(watch, reply);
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
    if (scope && !request[4] && !watch.disRoot) {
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
