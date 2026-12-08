// Copyright (c) 2026 bhgv
// EN: Draw and operate the Watch tree and reference graph inside an IDE window.
// RU: Рисовать и управлять деревом Watch и графом ссылок в окне IDE.

// EN: Collect the selected object's incoming and outgoing edges for display.
// RU: Собрать для отображения входящие и исходящие связи выбранного объекта.
desktopWatchLinks = function(watch, rows) {
    var focus = watch.focus;
    var incoming = watch.incoming[focus];
    var outgoing = watch.parents[focus];
    var at = 0;
    while (at < incoming.length) {
        var field = incoming[at];
        var added = rows.push([field, "", 0, false, false, false, field[0] + " > " + focus, field[0]]);
        at = at + 1;
    }
    var at = 0;
    while (at < outgoing.length) {
        var field = outgoing[at];
        var link = focus;
        if (_root.desktopWatchIdentity(field[1])) {
            link = link + " > " + field[1];
        }
        var added = rows.push([field, "", 0, false, false, false, link, field[1]]);
        at = at + 1;
    }
};


// EN: Bind the current immutable graph to the committed watch window.
// RU: Связать неизменяемый граф с опубликованным окном наблюдения.
paintDesktopWatch = function() {
    var watch = desktopWatch;
    var pane = _root.desktopRootWindow(watch.slot);
    var caption = pane.getInstanceAtDepth(1);
    var matches = !!caption && caption.text == "Debug: Watch";
    if (!!watch && matches) {
        var body = pane.getInstanceAtDepth(2);
        var drawn = _root.paintDesktopWatchPane(watch, pane, body, desktopDebugTaskRows);
    }
    return !!watch && matches;
};


// EN: Render an immutable snapshot in either a paired debugger pane or a local note.
// RU: Нарисовать копию в парной панели отладчика или локальном окне.
paintDesktopWatchPane = function(watch, pane, body, tasks) {
    var old = pane.getInstanceAtDepth(19);
    if (old) {
        var removed = old.removeMovieClip();
    }
    var workers = !!tasks.length;
    if (!workers && watch.mode == 3) {
        watch.mode = 0;
    }
    var retained = watch.sampled && watch.pinned.length && watch.mode == 2;
    body._visible = !(watch.ready || workers || retained);
    if (watch.ready || workers || retained) {
        var wide = Math.max(1, pane._hitWidth - 12);
        var height = Math.max(1, pane._hitHeight - body._y - 7);
        var canvas = pane.createEmptyMovieClip("watch", 19);
        canvas._x = 6;
        canvas._y = body._y;
        canvas._hitWidth = wide;
        canvas._hitHeight = height;
        var fill = _root.paintDesktopSVGRect(canvas, 0, 0, wide, height, 15660527);
        var tabs = canvas.createEmptyMovieClip("tabs", 1);
        var ids = [1, 2, 3];
        var labels = ["Locals", "Links", "Watch"];
        if (workers) {
            var choice = ids.push(4);
            var title = labels.push("Tasks");
        }
        if (watch.localEditor) {
            var choice = ids.push(5);
            var title = labels.push("Stack");
        }
        var buttons = _root.paintDesktopSVGSceneRow(tabs, 0, wide, ids, labels);
        var tabWidth = wide / ids.length;
        var tab = watch.mode;
        if (tab == 4 && !workers) {
            tab = 3;
        }
        var marker = _root.paintDesktopSVGRect(canvas, tabWidth * tab, 19, tabWidth, 2, 2442964);
        var painted = _root.paintDesktopWatchViewport(watch, canvas, wide, height, tasks);
    }
};
