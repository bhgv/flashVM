// Copyright (c) 2026 bhgv
// EN: Validate a complete state file and restore its viewports, pins and points.
// RU: Проверить весь файл и восстановить виды, закрепления и точки останова.


// EN: Apply source viewport metadata against this target's existing source catalog.
// RU: Применить параметры вида к существующему списку исходников этой цели.
restoreDesktopDebugTabs = function(watch, rows, active) {
    var group = watch.sourceGroup;
    if (watch.localEditor) {
        group = watch.localEditor.movieSourceGroup;
    } else {
        if (!group && rows.length) {
            group = _root.makeDesktopDebugTabs(watch, true);
            watch.sourceGroup = group;
        }
    }
    if (group) {
        var retained = _root.hideDesktopDebugTabs(group, false);
        var selected = false;
        var at = 0;
        while (at < rows.length) {
            var item = rows[at];
            var tab = group.names["unit:" + item[1]];
            if (group.remote) {
                tab = _root.desktopDebugTab(group, 0, unescape(item[2]), item[3]);
            }
            if (tab && tab[2] == unescape(item[2])) {
                tab.position = [item[4] * 1, item[5] * 1, item[6] * 1, item[7] * 1];
                if (active == at) {
                    selected = tab;
                }
            }
            at = at + 1;
        }
        if (selected) {
            group.history = [];
            group.cursor = 0 - 1;
            var shown = _root.visitDesktopDebugTab(group, selected, 0, 0, true);
        }
    }
};


// EN: Restore card positions and expressions, letting the active thread resolve values.
// RU: Восстановить положения и выражения карточек, оставив значения активному потоку.
restoreDesktopDebugPins = function(watch, rows, camera) {
    watch.pinned = [];
    watch.formats = [];
    watch.displayReveal = false;
    watch.selectedDisplay = false;
    watch.pinsVersion = (watch.pinsVersion | 0) + 1;
    watch.displayX = camera[2] * 1;
    watch.displayY = camera[3] * 1;
    watch.displayScale = Math.min(3, Math.max(0.025, camera[4] * 1));
    watch.mode = camera[1] | 0;
    var at = 0;
    while (at < rows.length) {
        var item = rows[at];
        var pin = [unescape(item[1]), unescape(item[2]), unescape(item[3])];
        if (item[4] == "1") {
            pin.position = [item[5] * 1, item[6] * 1];
        }
        pin.folded = item[7] == "1";
        watch.formats[pin[2] + "/" + pin[0]] = unescape(item[8]);
        var added = watch.pinned.push(pin);
        at = at + 1;
    }
};


// EN: Stage the replacement point set through each target's normal acknowledgement queue.
// RU: Заменить набор точек через штатную очередь подтверждения выбранной цели.
restoreDesktopDebugPoints = function(watch, rows) {
    var editor = watch.localEditor;
    var at = 0;
    if (editor) {
        while (at < editor.moviePoints.length) {
            var prior = editor.moviePoints[at];
            if (prior[2]) {
                var removed = _root.putDesktopMoviePoint(editor, prior[0], prior[1], false, false, "");
            }
            at = at + 1;
        }
        editor.moviePoints = [];
    } else {
        var existing = desktopBreakpointRows;
        var verb = "line ";
        if (_root.desktopDebugStateKind(watch) == "dis") {
            existing = desktopDisBreakpointRows;
            verb = "pc ";
        }
        while (at < existing.length) {
            var prior = existing[at];
            var removed = desktopChromeCommands.push([1, 44, verb + prior[1] + " " + prior[0]]);
            at = at + 1;
        }
    }
    var at = 0;
    while (at < rows.length) {
        var row = rows[at];
        var condition = unescape(row[3]);
        if (editor) {
            var set = _root.putDesktopMoviePoint(editor, row[1] * 1, row[2] * 1, true, false, condition);
        } else {
            var path = unescape(row[1]);
            var command = "line " + row[2] + " " + path;
            var dis = _root.desktopDebugStateKind(watch) == "dis" && row[0] == "B";
            if (dis) {
                command = "pc " + row[2] + " " + path;
            }
            if (condition) {
                command = "if " + row[2] + " " + path + "\t" + condition;
                if (dis) {
                    command = "if-pc " + row[2] + " " + path + "\t" + condition;
                }
            }
            var queued = desktopChromeCommands.push([1, 43, command]);
        }
        at = at + 1;
    }
};
