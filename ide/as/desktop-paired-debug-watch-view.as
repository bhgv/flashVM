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
    while (Math.max(0, incoming.length - at)) {
        var field = incoming[at];
        var added = rows.push([field, "", 0, false, false, false, field[0] + " > " + focus, field[0]]);
        at = at + 1;
    }
    var at = 0;
    while (Math.max(0, outgoing.length - at)) {
        var field = outgoing[at];
        var link = focus;
        if (_root.desktopWatchIdentity(field[1])) {
            link = link + " > " + field[1];
        }
        var added = rows.push([field, "", 0, false, false, false, link, field[1]]);
        at = at + 1;
    }
};


// EN: Paint one role-colored row and its selected reference or pinned state.
// RU: Нарисовать строку с цветом типа, выбранной ссылкой и закреплением.
desktopWatchRow = function(list, row, watch, index, width) {
    var field = row[0];
    var cell = list.createEmptyMovieClip("row" + index, index + 1);
    cell._y = index * 18;
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var selected = !!row[1] * !row[1].indexOf(watch.selected) * !(row[1].length - watch.selected.length);
    var background = 15660527 - selected * 1051693 - (index % 2) * 263172;
    if (!!watch.changed[row[1]]) {
        background = 16770440;
    }
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 18, background);
    var x = 4 + Math.min(7, row[2]) * 12;
    var caption = field[3];
    if (row[6]) {
        caption = row[6] + "  " + caption;
    }
    if (row[3]) {
        var marker = _root.desktopCodeText(cell, "branch", 2, x, 0, 12, 17, 3949840);
        marker.text = "+";
        if (row[4]) {
            marker.text = "-";
        }
    }
    var scope = watch.paths[row[1]][2];
    var value = _root.desktopWatchValue(field, watch.formats[scope + "/" + row[1]]);
    if (row[5]) {
        value = value + "  cycle";
    }
    var split = Math.max(90, Math.floor(width * 53 / 100));
    var name = _root.desktopCodeText(cell, "name", 3, x + 12, 0, split - x - 12, 17, 2110501);
    name.text = caption;
    var detail = _root.desktopCodeText(cell, "detail", 4, split, 0, width - split - 29, 17, 2057612);
    detail.text = value;
    if (!!row[1] * !!field[2]) {
        var pin = _root.desktopCodeText(cell, "pin", 5, width - 25, 0, 25, 17, 7292447);
        pin.text = "+";
        if (_root.desktopWatchIsPinned(watch, row[1])) {
            pin.text = "×";
        }
    }
};


// EN: Bind the current immutable graph to the committed watch window.
// RU: Связать неизменяемый граф с опубликованным окном наблюдения.
paintDesktopWatch = function() {
    var watch = desktopWatch;
    var pane = _root.desktopRootWindow(watch.slot);
    var caption = pane.getInstanceAtDepth(1);
    var matches = !!caption * !caption.text.indexOf("Debug: Watch") * !(caption.text.length - 12);
    if (!!watch * matches) {
        var body = pane.getInstanceAtDepth(2);
        var drawn = _root.paintDesktopWatchPane(watch, pane, body, desktopDebugTaskRows);
    }
    return !!watch * matches;
};


// EN: Render an immutable snapshot in either a paired debugger pane or a local note.
// RU: Нарисовать копию в парной панели отладчика или локальном окне.
paintDesktopWatchPane = function(watch, pane, body, tasks) {
    var old = pane.getInstanceAtDepth(19);
    if (old) {
        var removed = old.removeMovieClip();
    }
    var workers = !!tasks.length;
    if (!workers * !(watch.mode - 3)) {
        watch.mode = 0;
    }
    var retained = watch.sampled * !!watch.pinned.length * !(watch.mode - 2);
    body._visible = !(watch.ready + workers + retained);
    if (watch.ready + workers + retained) {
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
        var labels = ["Tree", "Links", "Watch"];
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
        var tab = watch.mode - !(watch.mode - 4) * !workers;
        var marker = _root.paintDesktopSVGRect(canvas, tabWidth * tab, 19, tabWidth, 2, 2442964);
        var list = canvas.createEmptyMovieClip("rows", 2);
        var taskTab = !(watch.mode - 3);
        var stackTab = !(watch.mode - 4);
        var rows = tasks;
        list._y = 23;
        if (!taskTab + stackTab) {
            if (stackTab) {
                rows = watch.stack;
            } else {
                rows = _root.desktopWatchValueRows(canvas, list, watch, wide, height);
            }
        }
        var count = Math.max(0, Math.floor((height - list._y - 21) / 18));
        watch.top = Math.max(0, Math.min(watch.top, rows.length - count));
        watch.rows = rows;
        var at = 0;
        while (Math.max(0, count - at) * Math.max(0, rows.length - watch.top - at)) {
            if (taskTab) {
                var painted = _root.paintDesktopDebugTask(list, rows[watch.top + at], at, wide - 2);
            } else {
                var painted = _root.desktopWatchRow(list, rows[watch.top + at], watch, at, wide - 2);
            }
            at = at + 1;
        }
        var footer = _root.desktopCodeText(canvas, "footer", 3, 4, height - 19, wide - 8, 18, 4738905);
        if (watch.partial * !taskTab) {
            footer.text = "Partial snapshot";
        }
        if (!rows.length) {
            footer.text = "Pause the selected target to inspect it";
        }
        if (!watch.ready * retained) {
            footer.text = "Running · values from last stop";
        }
        var context = _root.paintDesktopWatchMenu(watch, canvas);
        if (watch.ready * !!watch.sourceNote * !taskTab) {
            footer.text = watch.sourceNote;
        }
    }
};
