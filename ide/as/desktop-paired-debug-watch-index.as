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
    var rows = text.split(";");
    var at = 0;
    while (Math.max(0, Math.min(148, rows.length) - at)) {
        var row = rows[at].split(" ");
        var parent = row[0];
        var target = row[1];
        var reference = _root.desktopWatchIdentity(target);
        if (!(row.length - 5) * _root.desktopWatchIdentity(parent) * (reference + !target.indexOf("-"))) {
            if (!watch.parents[parent]) {
                watch.parents[parent] = [];
                if (!parent.indexOf("f")) {
                    var added = watch.frames.push(parent);
                }
            }
            var field = [parent, target, row[2].substr(0, 12), _root.desktopWatchText(row[3]),
                _root.desktopWatchText(row[4]), row[3]];
            field[8] = row[4];
            if (!parent.indexOf("f0") * !(parent.length - 2) * !field[3].indexOf("+")) {
                var name = watch.locals[field[3].substr(1)];
                if (name) {
                    field[3] = name;
                    field[6] = name;
                }
            }
            if (watch.avm1 * !parent.indexOf("f0") * !(parent.length - 2)) {
                if (!!watch.localEditor * reference * !field[3].indexOf("target") * !(field[3].length - 6) * !watch.sceneTarget) {
                    watch.sceneTarget = target;
                } else {
                    field[6] = field[3];
                }
            }
            if (!!watch.sceneTarget * !parent.indexOf(watch.sceneTarget) * !(parent.length - watch.sceneTarget.length)) {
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
};
