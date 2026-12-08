// Copyright (c) 2026 bhgv
// EN: Paint acknowledged source breakpoints next to the line numbers.
// RU: Показать подтверждённые точки рядом с номерами строк.

desktopBreakpointPaths = [];
desktopBreakpointNames = [];
desktopDisBreakpointRows = []; // Confirmed exact module paths and PCs / модули Dis и PC.
desktopBreakpointPartial = false; // The remote snapshot omitted points / удалённый снимок неполон.
desktopBreakpointTransfer = false; // Incomplete incoming point list / незавершённый список.
desktopBreakpointRows = []; // Confirmed exact source coordinates / подтверждённые координаты.


// EN: Share the player's case-sensitive slash convention, including VFS root paths.
// RU: Применить разделители плеера с учётом регистра и корня VFS.
desktopBreakpointPath = function(name) {
    var path = name.split("\\").join("/");
    var start = 0;
    while (start < path.length && path.charAt(start) == "/") {
        start = start + 1;
    }
    return "/" + path.substr(start);
};


// EN: Find the confirmed line set for the exact path or a unique alias.
// RU: Найти подтверждённые строки по точному пути либо единственному имени.
desktopBreakpointLines = function(path) {
    var lines = false;
    if (path) {
        var full = _root.desktopBreakpointPath(path);
        lines = desktopBreakpointPaths[full];
        if (!lines) {
            var parts = full.split("/");
            lines = desktopBreakpointNames["/" + parts[parts.length - 1]];
        }
    }
    return lines;
};


// EN: Use a narrow TextField with the gutter's row geometry to keep markers aligned.
// RU: Узкое текстовое поле использует геометрию строк нумерации.
paintDesktopBreakpoints = function(editor) {
    var pane = editor.pane;
    var gutter = pane.lineNumbers;
    var marker = pane.breakpointMarks;
    var lines = _root.desktopBreakpointLines(editor.path);
    if (editor.debugUnit) {
        lines = _root.desktopMoviePointLines(editor);
    }
    var changed = false;
    if ((lines || editor.executionLine) && gutter && !editor.closed) {
        var shown = gutter.text.split("\n");
        var out = [];
        var at = 0;
        while (at < shown.length) {
            var dot = "";
            var enabled = lines["l" + shown[at]];
            if (enabled) {
                dot = "●";
                if (enabled == 1 && editor.debugUnit) {
                    dot = "○";
                }
                if (enabled == 3) {
                    dot = "◆";
                }
            }
            if (editor.executionLine && editor.executionLine == shown[at] * 1) {
                dot = "▶" + dot;
            }
            var choice = out.push(dot);
            at = at + 1;
        }
        var text = out.join("\n");
        if (text.indexOf("●") >= 0 || text.indexOf("○") >= 0 ||
            text.indexOf("◆") >= 0 || text.indexOf("▶") >= 0) {
            if (!marker) {
                marker = pane.createTextField("breakpointMarks", 16, gutter._x - 3, gutter._y, 20, gutter._height);
                var style = gutter.getNewTextFormat();
                style.color = 12527669;
                style.align = "left";
                var formatted = marker.setNewTextFormat(style);
                marker.multiline = true;
                marker.wordWrap = false;
            }
            changed = !marker._visible || marker.text != text ||
                marker._x != gutter._x - 3 || marker._y != gutter._y || marker._height != gutter._height;
            if (changed) {
                marker._x = gutter._x - 3;
                marker._y = gutter._y;
                marker._height = gutter._height;
                marker.text = text;
                marker._visible = true;
            }
        } else {
            changed = !!marker._visible;
            if (changed) {
                marker._visible = false;
            }
        }
    } else {
        changed = !!marker._visible;
        if (changed) {
            marker._visible = false;
        }
    }
    return changed;
};


// EN: Assemble ASCII breakpoint rows before replacing the visible point set.
// RU: Собрать строки точек ASCII до замены показанного набора.
recvDesktopBreakpointView = function(wire) {
    var partial = ("0x" + wire.substr(29, 8)) * 1;
    var offset = ("0x" + wire.substr(37, 8)) * 1;
    var length = ("0x" + wire.substr(45, 8)) * 1;
    var part = wire.substr(53);
    if (!length && !offset) {
        length = part.length;
    }
    if (!offset) {
        desktopBreakpointTransfer = [length, partial, ""];
    }
    var transfer = desktopBreakpointTransfer;
    if (transfer && length <= 40960 && transfer[0] == length && transfer[1] == partial &&
        offset == transfer[2].length && offset + part.length <= length) {
        transfer[2] = transfer[2] + part;
        if (transfer[2].length == length) {
            var received = _root.recvDesktopBreakpoints(transfer[2], partial);
            desktopBreakpointTransfer = false;
        }
    } else {
        desktopBreakpointTransfer = false;
    }
};


// EN: Replace the complete copied set only after the owner publishes it.
// RU: Заменить весь скопированный набор только после публикации владельцем.
recvDesktopBreakpoints = function(text, partial) {
    var paths = [];
    var aliases = [];
    var coordinates = [];
    var disPoints = [];
    var rows = text.split("\n");
    var at = 0;
    while (at < rows.length) {
        var row = rows[at].split(" ");
        var path = _root.desktopWatchText(row[2], 512);
        if ((row.length == 3 || row.length == 4) && row[0] == "D" && path) {
            var stored = disPoints.push([row[2], row[1] * 1, _root.desktopWatchText(row[3], 512)]);
        }
        if ((row.length == 3 || row.length == 4) && row[0] == "L" && row[1] * 1 > 0 && path) {
            var file = _root.desktopBreakpointPath(path);
            if (!paths[file]) {
                paths[file] = [];
            }
            paths[file]["l" + row[1]] = 2;
            if (row.length == 4) {
                paths[file]["l" + row[1]] = 3;
                paths[file]["if" + row[1]] = _root.desktopWatchText(row[3], 512);
            }
        }
        if ((row.length == 3 || row.length == 4) && row[0] * 1 > 0 && path) {
            path = _root.desktopBreakpointPath(path);
            var lines = paths[path];
            if (!lines) {
                lines = [];
                paths[path] = lines;
            }
            lines["l" + row[0]] = 2;
            if (row.length == 4) {
                lines["l" + row[0]] = 3;
                lines["if" + row[0]] = _root.desktopWatchText(row[3], 512);
            }
            var stored = coordinates.push([path, row[0] * 1, lines["if" + row[0]] || ""]);
            if (row[1] * 1 == 1) {
                var parts = path.split("/");
                aliases["/" + parts[parts.length - 1]] = lines;
            }
        }
        at = at + 1;
    }
    desktopBreakpointPaths = paths;
    desktopBreakpointNames = aliases;
    desktopBreakpointRows = coordinates;
    desktopDisBreakpointRows = disPoints;
    desktopBreakpointPartial = !!partial;
    var changed = false;
    var slot = 1;
    while (slot < desktopEditors.length) {
        var editor = desktopEditors[slot];
        if (editor) {
            var painted = _root.paintDesktopBreakpoints(editor);
            changed = changed || painted;
        }
        slot = slot + 1;
    }
    if (desktopWatch.sourceGroup.active) {
        var painted = _root.paintDesktopBreakpoints(desktopWatch.sourceGroup.active);
        changed = changed || painted;
    }
    if (changed) {
        var presented = _root.presentDesktopEditor();
    }
};
