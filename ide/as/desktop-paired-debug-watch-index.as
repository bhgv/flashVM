// Copyright (c) 2026 bhgv
// EN: Index copied fields, frame roots and incoming references at one stop.
// RU: Индексировать копии полей, корней кадров и входящих ссылок одной остановки.


// EN: Build forward and incoming adjacency indexes from complete counted rows.
// RU: Построить индексы исходящих и входящих связей из полных строк с длиной.
desktopWatchIndex = function(watch, text) {
    watch.parents = [];
    watch.incoming = [];
    watch.frames = [];
    watch.sceneTarget = "";
    watch.completeMask = 0;
    var rows = text.split(";");
    var at = 0;
    while (at < rows.length && at < 149) {
        var record = rows[at];
        if (record.charAt(0) == "!" && record.length == 5) {
            watch.completeMask = ("0x" + record.substr(1)) * 1;
        }
        var row = record.split(" ");
        var parent = row[0];
        var target = row[1];
        var reference = _root.desktopWatchIdentity(target);
        if (row.length == 5 && _root.desktopWatchIdentity(parent) && (reference || target == "-")) {
            if (!watch.parents[parent]) {
                watch.parents[parent] = [];
                if (parent.indexOf("f") == 0) {
                    var added = watch.frames.push(parent);
                }
            }
            var field = [parent, target, row[2].substr(0, 12), _root.desktopWatchText(row[3]),
                _root.desktopWatchText(row[4]), row[3]];
            field[8] = row[4];
            if (parent == "f0" && field[3].indexOf("+") == 0) {
                var name = watch.locals[field[3].substr(1)];
                if (name) {
                    field[3] = name;
                    field[6] = name;
                }
            }
            if (watch.avm1 && parent == "f0") {
                if (watch.localEditor && reference && field[3] == "target" && !watch.sceneTarget) {
                    watch.sceneTarget = target;
                } else {
                    field[6] = field[3];
                }
            }
            if (watch.sceneTarget && parent == watch.sceneTarget) {
                field[6] = field[3];
                field[7] = true;
            }
            var kept = watch.parents[parent].push(field);
            if (reference) {
                if (!watch.incoming[target]) {
                    watch.incoming[target] = [];
                }
                var alias = watch.incoming[target].push(field);
            }
        }
        at = at + 1;
    }
    if (at < rows.length) {
        watch.completeMask = 0;
    }
};
