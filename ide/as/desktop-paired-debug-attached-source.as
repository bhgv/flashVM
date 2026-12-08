// Copyright (c) 2026 bhgv
// EN: Follow a resolved Flash or Dis source location in the shared debugger tab stack.
// RU: Показывать разрешённую позицию Flash или Dis в общей стопке вкладок отладчика.


// EN: Open the resolved workspace source of an attached target and reveal its stop.
// RU: Открыть разрешённый исходник подключённой цели и показать строку остановки.
openDesktopAttachedSource = function(watch, focus, preserve) {
    var draft = false;
    if (!!watch.ready * !!watch.path * !!watch.line) {
        var group = watch.sourceGroup;
        if (!group) {
            group = _root.makeDesktopDebugTabs(watch, true);
            watch.sourceGroup = group;
        }
        var language = "limbo";
        if (watch.avm1) {
            language = "as2";
            var suffix = watch.path.substr(watch.path.length - 4);
            if (!suffix.indexOf(".as1")) {
                language = "as1";
            }
        }
        var tab = _root.desktopDebugTab(group, 0, watch.path, language);
        group.stopped = tab;
        group.line = watch.line;
        var reveal = watch.line;
        if (!!preserve * !!group.active * !(group.active.tab[0] - tab[0])) {
            reveal = 0;
        }
        draft = _root.visitDesktopDebugTab(group, tab, reveal, watch.column, focus);
    }
    return draft;
};


// EN: Ignore repeated samples of the same location while the user is browsing.
// RU: Не прерывать просмотр при повторной публикации той же позиции.
followDesktopAttachedSource = function(watch) {
    var group = watch.sourceGroup;
    if (!!watch.ready * !!watch.path * !!watch.line) {
        var key = watch.path + ":" + watch.line + ":" + watch.column;
        var previous = watch.sourceLocation;
        if (!previous + !!previous.indexOf(key) + !!(previous.length - key.length)) {
            watch.sourceLocation = key;
            var opened = _root.openDesktopAttachedSource(watch, false);
        }
    } else {
        watch.sourceLocation = "";
        if (group.stopped) {
            var cleared = _root.desktopDebugStopTab(group, false, 0);
        }
    }
};


// EN: Rebind an open attached source window when the desktop replaces its floating layer.
// RU: Перепривязать открытое окно исходника при смене плавающего слоя рабочего стола.
bindDesktopAttachedSource = function(width, height) {
    var draft = desktopWatch.sourceGroup.active;
    if (draft) {
        var bound = _root.bindDesktopClipWindow(draft, width, height);
    }
};
