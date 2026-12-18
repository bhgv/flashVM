// Copyright (c) 2026 bhgv
// EN: Serialize paused debugger settings and source viewports without copying VM values.
// RU: Сохранять настройки отладчика и виды исходников без копирования значений VM.


// EN: Identify the debugger kind so a state cannot be restored into a different engine.
// RU: Определить тип отладчика, чтобы состояние не применялось к другому движку.
desktopDebugStateKind = function(watch) {
    var kind = "dis";
    if (watch.avm1 || (desktopDebugTask && !desktopDisTasks)) {
        kind = "flash";
    }
    if (watch.localEditor) {
        kind = "movie";
    }
    return kind;
};


// EN: Serialize one tab, including its cursor, selection and both scroll offsets.
// RU: Записать вкладку, её каретку, выделение и обе координаты прокрутки.
desktopDebugStateTab = function(tab) {
    var position = tab.position || [0, 0, 0, 0];
    return ["T", tab[1] || 0, escape(tab[2]), tab[4], position[0], position[1], position[2], position[3]].join("|");
};


// EN: Capture one Watch board, preserving card geometry, format and collapse state.
// RU: Снять состояние поля Watch с геометрией карточек, форматом и свёрткой.
desktopDebugStatePins = function(watch, rows) {
    var camera = rows.push(["W", watch.mode, watch.displayX || 0, watch.displayY || 0, watch.displayScale || 1].join("|"));
    var at = 0;
    while (at < watch.pinned.length) {
        var pin = watch.pinned[at];
        var format = watch.formats[pin[2] + "/" + pin[0]] || "";
        var positioned = !!pin.position;
        var x = pin.position[0] || 0;
        var y = pin.position[1] || 0;
        var item = ["P", escape(pin[0]), escape(pin[1]), escape(pin[2]), positioned | 0, x, y];
        var flags = item.push(pin.folded | 0, escape(format));
        var row = rows.push(item.join("|"));
        at = at + 1;
    }
};


// EN: Save desired local points and confirmed attached points, including conditions.
// RU: Сохранить запрошенные локальные и подтверждённые подключённые точки с условиями.
desktopDebugStatePoints = function(watch, rows) {
    var editor = watch.localEditor;
    var points = desktopBreakpointRows;
    if (editor) {
        points = editor.moviePoints;
    }
    if (!editor && _root.desktopDebugStateKind(watch) == "dis") {
        points = desktopDisBreakpointRows;
    }
    var at = 0;
    while (at < points.length) {
        var point = points[at];
        if (editor) {
            var pending = point[6];
            var condition = point[4];
            if (pending) {
                condition = pending[2];
            }
            if (point[2]) {
                var added = rows.push(["B", point[0], point[1], escape(condition || "")].join("|"));
            }
        } else {
            if (point[3] && point[4]) {
                var added = rows.push(["L", escape(point[3]), point[4], escape(point[2] || "")].join("|"));
            } else {
                var added = rows.push(["B", escape(point[0]), point[1], escape(point[2] || "")].join("|"));
            }
        }
        at = at + 1;
    }
};


// EN: Freeze editor and Watch metadata into an escaped versioned text record.
// RU: Зафиксировать метаданные редактора и Watch в версионированной записи.
encodeDesktopDebugState = function(watch) {
    var group = watch.sourceGroup;
    if (watch.localEditor) {
        group = watch.localEditor.movieSourceGroup;
    }
    var rows = ["flashvm-debug-state 1", "K|" + _root.desktopDebugStateKind(watch)];
    if (group) {
        var saved = _root.saveDesktopDebugVisit(group);
        var index = 0 - 1;
        if (group.active) {
            index = group.active.tab[0];
        }
        var active = rows.push("A|" + index);
        var at = 0;
        while (at < group.tabs.length) {
            var tab = rows.push(_root.desktopDebugStateTab(group.tabs[at]));
            at = at + 1;
        }
    }
    var pins = _root.desktopDebugStatePins(watch, rows);
    var points = _root.desktopDebugStatePoints(watch, rows);
    var end = rows.push("E", "");
    return rows.join("\n");
};
