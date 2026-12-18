// Copyright (c) 2026 bhgv
// EN: Reveal a stopped source value in the Watch tree and synchronize the caret.
// RU: Показывать значение остановки в дереве Watch и синхронизировать каретку.


// EN: Open only the selected path's ancestors and ask the pane to reveal its row.
// RU: Раскрыть предков выбранного пути и прокрутить панель к его строке.
revealDesktopWatchPath = function(watch, path) {
    if (watch.ready && watch.paths[path]) {
        var separator = path.indexOf("/");
        if (separator >= 0) {
            watch.open[path.substr(0, separator)] = false;
            separator = path.indexOf("/", separator + 1);
            while (separator >= 0) {
                watch.open[path.substr(0, separator)] = true;
                separator = path.indexOf("/", separator + 1);
            }
        }
        watch.mode = 0;
        watch.selected = path;
        watch.revealPath = path;
        if (watch.localEditor && (!watch.window || watch.window.closed)) {
            var opened = _root.openDesktopMovieWatch(watch.localEditor);
        }
        var painted = _root.refreshDesktopWatch(watch);
    }
};


// EN: Render the existing local or attached Watch without stealing keyboard focus.
// RU: Перерисовать локальный или подключённый Watch, сохранив фокус клавиатуры.
refreshDesktopWatch = function(watch) {
    if (watch.localEditor) {
        var pane = watch.window.pane;
        if (pane && !watch.window.closed) {
            var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, watch.tasks);
            var shown = _root.presentDesktopEditor(pane);
        }
    } else {
        if (_root.paintDesktopWatch()) {
            var shown = _root.presentDesktopEditor(_root.desktopRootWindow(watch.slot));
        }
    }
};


// EN: Look up a visible caret at a new position or in a newly stopped snapshot.
// RU: Найти видимую каретку в новой позиции или в новом снимке остановки.
followDesktopDebugCaret = function(editor) {
    var frame = editor.frame;
    if (editor.debugSource && frame && editor.focused) {
        var watch = _root.desktopDebugSourceWatch(editor);
        var caret = frame[5][4];
        var moved = editor.watchCaret != caret;
        var stopped = editor.watchSerial != watch.serial;
        if (watch.ready && (moved || (stopped && watch.mode == 0))) {
            editor.watchCaret = caret;
            editor.watchSerial = watch.serial;
            var offset = caret - frame[5][0];
            if (offset >= 0 && offset <= frame[2].length) {
                var word = _root.desktopDebugSourceWord(editor, frame[2].scalarCount(0, offset));
                if (word) {
                    var path = _root.desktopDebugWordPath(watch, word);
                    if (path) {
                        var shown = _root.revealDesktopWatchPath(watch, path);
                    }
                }
            }
        }
    }
};


// EN: Choose a scroll position for a requested path in the newly expanded tree.
// RU: Выбрать положение прокрутки для пути в раскрытом дереве.
positionDesktopWatchReveal = function(watch, rows, count) {
    if (watch.revealPath) {
        var seek = 0;
        while (seek < rows.length && rows[seek][1] != watch.revealPath) {
            seek = seek + 1;
        }
        if (seek == rows.length && watch.paths[watch.revealPath]) {
            var entry = watch.paths[watch.revealPath];
            var shown = rows.push([entry[0], watch.revealPath, 0, false, false, false, entry[1]]);
        }
        if (seek < rows.length) {
            watch.top = Math.max(0, seek - Math.floor(count / 2));
        }
        watch.revealPath = "";
    }
};
