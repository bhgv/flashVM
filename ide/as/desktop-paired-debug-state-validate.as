// Copyright (c) 2026 bhgv
// EN: Validate a complete state file and restore its viewports, pins and points.
// RU: Проверить весь файл и восстановить виды, закрепления и точки останова.


// EN: Check a numeric field before it can enter geometry or a native command.
// RU: Проверить число перед использованием в геометрии или нативной команде.
desktopDebugStateNumber = function(text, minimum, maximum, integer) {
    var value = text * 1;
    return !!text.length && value >= minimum && value <= maximum && (!integer || Math.floor(value) == value);
};


// EN: Admit ordinary source paths before passing them to a reader or point command.
// RU: Проверить путь до передачи читалке или команде точки останова.
desktopDebugStatePath = function(path, limit) {
    var valid = !!path.length && path.length <= limit;
    var at = 0;
    while (valid && at < path.length) {
        var code = path.charCodeAt(at);
        valid = code >= 32 && code != 127;
        at = at + 1;
    }
    return valid;
};


// EN: Validate one persisted source row, including scalar offsets and viewport bounds.
// RU: Проверить строку исходника, включая позиции символов и границы вида.
desktopDebugStateSourceRow = function(row, kind, number) {
    var unit = row[1] * 1;
    var path = unescape(row[2]);
    return row.length == 8 && number(row[1], 0, 16777215, true) &&
        ((kind == "movie" && unit > 0) || (kind != "movie" && !unit)) &&
        _root.desktopDebugStatePath(path, 512) &&
        (row[3] == "as1" || row[3] == "as2" || row[3] == "as3" || row[3] == "limbo") &&
        number(row[4], 0, 262144, true) && number(row[5], 0, 262144, true) &&
        number(row[6], 0, 262144, true) && number(row[7], 0, 262144, true);
};


// EN: Check a complete Watch card and its bounded geometry.
// RU: Проверить карточку Watch и границы её геометрии.
desktopDebugStatePinRow = function(row, number) {
    return row.length == 9 && !!row[1].length && row[1].length <= 4096 &&
        row[2].length <= 4096 && row[3].length <= 4096 && row[8].length <= 80 &&
        number(row[4], 0, 1, true) && number(row[7], 0, 1, true) &&
        number(row[5], 0 - 1000000, 1000000, false) && number(row[6], 0 - 1000000, 1000000, false);
};


// EN: Admit exact source coordinates or a Dis PC tied to its owning module.
// RU: Принять точную позицию исходника либо PC Dis, связанный с модулем.
desktopDebugStatePointRow = function(row, kind, number) {
    var coordinate = unescape(row[1]);
    var condition = unescape(row[3]);
    var readable = coordinate.indexOf("/") == 0 && _root.desktopDebugStatePath(coordinate, 256);
    var limits = number(row[2], 1, 16777215, true);
    if (kind == "dis" && row[0] == "B") {
        limits = number(row[2], 0, 16777215, true);
    }
    var module = kind == "dis" && row[0] == "B" && coordinate.length > 0 &&
        !!_root.desktopWatchText(coordinate, 512);
    return row.length == 4 && limits && condition.length <= 256 && condition.indexOf("\n") < 0 &&
        ((kind == "movie" && number(row[1], 1, 16777215, true)) ||
         ((kind == "flash" || (kind == "dis" && row[0] == "L")) && readable) || module);
};


// EN: Validate the whole record before changing a view or submitting breakpoint commands.
// RU: Проверить всю запись до изменения окна или отправки команд точек.
restoreDesktopDebugState = function(watch, text) {
    var kind = _root.desktopDebugStateKind(watch);
    var rows = text.split("\n");
    var valid = rows[0] == "flashvm-debug-state 1" && rows[1] == "K|" + kind &&
        rows[rows.length - 2] == "E" && rows[rows.length - 1] == "";
    var tabs = [];
    var pins = [];
    var points = [];
    var active = 0 - 1;
    var camera = false;
    var number = _root.desktopDebugStateNumber;
    var at = 2;
    while (valid && at < rows.length - 2) {
        var row = rows[at].split("|");
        var type = row[0];
        valid = false;
        if (type == "T") {
            valid = _root.desktopDebugStateSourceRow(row, kind, number);
            if (valid) {
                var added = tabs.push(row);
            }
        }
        if (type == "A") {
            valid = row.length == 2 && number(row[1], 0 - 1, 65535, true);
            active = row[1] * 1;
        }
        if (type == "W") {
            valid = !camera && row.length == 5 && number(row[1], 0, 4, true) &&
                number(row[2], 0 - 1000000, 1000000, false) && number(row[3], 0 - 1000000, 1000000, false) &&
                number(row[4], 0.001, 3, false);
            camera = row;
        }
        if (type == "P") {
            valid = pins.length < 32 && _root.desktopDebugStatePinRow(row, number);
            if (valid) {
                var added = pins.push(row);
            }
        }
        if (type == "B" || (kind == "dis" && type == "L")) {
            valid = points.length < 128 && _root.desktopDebugStatePointRow(row, kind, number);
            if (valid) {
                var added = points.push(row);
            }
        }
        at = at + 1;
    }
    valid = valid && !!camera && active < tabs.length;
    if (valid) {
        var applied = _root.restoreDesktopDebugTabs(watch, tabs, active);
        var picked = _root.restoreDesktopDebugPins(watch, pins, camera);
        var staged = _root.restoreDesktopDebugPoints(watch, points);
    }
    return valid;
};
