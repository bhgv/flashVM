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
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 18, 15660527 - selected * 1051693 - (index % 2) * 263172);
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
    var value = field[2];
    if (field[4]) {
        value = value + "  " + field[4];
    }
    if (_root.desktopWatchIdentity(field[1]) * !row[6]) {
        value = value + "  #" + field[1].substr(1);
    }
    if (row[5]) {
        value = value + "  cycle";
    }
    var split = Math.max(90, Math.floor(width * 53 / 100));
    var name = _root.desktopCodeText(cell, "name", 3, x + 12, 0, split - x - 12, 17, 2110501);
    name.text = caption;
    var detail = _root.desktopCodeText(cell, "detail", 4, split, 0, width - split - 29, 17, 2057612);
    detail.text = value;
    if (row[1]) {
        var pin = _root.desktopCodeText(cell, "pin", 5, width - 25, 0, 25, 17, 7292447);
        pin.text = "Pin";
        if (watch.pins[row[1]]) {
            pin.text = "*";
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
    var drawn = false;
    if (!!watch * matches) {
        var body = pane.getInstanceAtDepth(2);
        var old = pane.getInstanceAtDepth(19);
        if (old) {
            var removed = old.removeMovieClip();
        }
        body._visible = !watch.ready;
        if (watch.ready) {
            var wide = Math.max(1, pane._hitWidth - 12);
            var height = Math.max(1, pane._hitHeight - body._y - 7);
            var canvas = pane.createEmptyMovieClip("watch", 19);
            canvas._x = 6;
            canvas._y = body._y;
            canvas._hitWidth = wide;
            canvas._hitHeight = height;
            var fill = _root.paintDesktopSVGRect(canvas, 0, 0, wide, height, 15660527);
            var tabs = canvas.createEmptyMovieClip("tabs", 1);
            var buttons = _root.paintDesktopSVGSceneRow(tabs, 0, wide, [1, 2, 3], ["Tree", "Links", "Pins"]);
            var marker = _root.paintDesktopSVGRect(canvas, wide * watch.mode / 3, 19, wide / 3, 2, 2442964);
            var list = canvas.createEmptyMovieClip("rows", 2);
            list._y = _root.desktopWatchSourceControls(canvas, watch, wide);
            var rows = [];
            watch.visits = 0;
            if (!(watch.mode - 1) * !!watch.focus) {
                var links = _root.desktopWatchLinks(watch, rows);
                if (Math.max(0, height - 122)) {
                    var graph = _root.desktopWatchGraph(canvas, watch, wide, list._y);
                    list._y = list._y + 37;
                }
            } else {
                var at = 0;
                while (Math.max(0, watch.frames.length - at)) {
                    var frame = watch.frames[at];
                    if (!watch.mode) {
                        var item = rows.push([[frame, "-", "", "Frame " + frame.substr(1), "", ""],
                            frame, 0, true, !watch.open[frame], false]);
                    }
                    if (!watch.open[frame] + !!watch.mode) {
                        var fields = _root.desktopWatchChildren(watch, rows, frame, frame, "|", !watch.mode);
                    }
                    at = at + 1;
                }
            }
            var count = Math.max(0, Math.floor((height - list._y - 21) / 18));
            watch.top = Math.max(0, Math.min(watch.top, rows.length - count));
            watch.rows = rows;
            var at = 0;
            while (Math.max(0, count - at) * Math.max(0, rows.length - watch.top - at)) {
                var painted = _root.desktopWatchRow(list, rows[watch.top + at], watch, at, wide - 2);
                at = at + 1;
            }
            var footer = _root.desktopCodeText(canvas, "footer", 3, 4, height - 19, wide - 8, 18, 4738905);
            if (watch.partial) {
                footer.text = "Partial snapshot";
            }
            if (!rows.length) {
                footer.text = "No values in this view";
            }
            if (watch.sourceNote) {
                footer.text = watch.sourceNote;
            }
        }
        drawn = true;
    }
    return drawn;
};
