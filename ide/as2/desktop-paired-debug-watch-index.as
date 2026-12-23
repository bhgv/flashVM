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
    watch.keys = [];
    var indexed = _root.desktopWatchAddRows(watch, text, false);
};


// EN: Add a copied page without duplicating edges from the initial sample.
// RU: Добавить скопированную страницу без повтора связей исходного снимка.
desktopWatchAddRows = function(watch, text, append, pageRoot) {
    var rows = text.split(";");
    var at = 0;
    var added = 0;
    var first = watch.pageIdentity;
    if (pageRoot) {
        watch.pageIdentity = first + 1000;
    }
    while (at < rows.length && at < 149) {
        var record = rows[at];
        if (record.charAt(0) == "!" && record.length == 5) {
            watch.completeMask = ("0x" + record.substr(1)) * 1;
        }
        var row = record.split(" ");
        var parent = row[0];
        var target = row[1];
        if (pageRoot) {
            parent = _root.desktopDisPageIdentity(parent, pageRoot, first);
            target = _root.desktopDisPageIdentity(target, pageRoot, first);
        }
        var reference = _root.desktopWatchIdentity(target);
        var key = parent + "/" + row[3];
        var old = watch.keys[key];
        if (row.length == 5 && _root.desktopWatchIdentity(parent) && (reference || target == "-") &&
            (!append || !old)) {
            if (!watch.parents[parent]) {
                watch.parents[parent] = [];
                if (parent.indexOf("f") == 0) {
                    var added = watch.frames.push(parent);
                }
            }
            var field = [parent, target, row[2].substr(0, 12), _root.desktopWatchText(row[3]),
                _root.desktopWatchText(row[4]), row[3]];
            field[8] = row[4];
            if (parent == (watch.disRoot || "f0") && field[3].indexOf("+") == 0) {
                var offset = field[3].substr(1);
                var name = watch.locals[offset];
                if (name) {
                    field[3] = name;
                    field[6] = name;
                    var symbol = watch.localKeys[offset];
                    if (watch.disRoot && watch.localCounts[symbol] == 1) {
                        field[5] = symbol;
                    }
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
            watch.keys[key] = field;
            added = added + 1;
            if (reference) {
                if (!watch.incoming[target]) {
                    watch.incoming[target] = [];
                }
                var alias = watch.incoming[target].push(field);
            }
        }
        if (append && old && old[1] == "-" && reference && old[2] == row[2] && old[8] == row[4]) {
            old[1] = target;
            if (!watch.incoming[target]) {
                watch.incoming[target] = [];
            }
            var alias = watch.incoming[target].push(old);
            added = added + 1;
        }
        at = at + 1;
    }
    if (at < rows.length) {
        watch.completeMask = 0;
    }
    return added;
};


// EN: Attach fragment-local object IDs to the loaded array without colliding with other fragments.
// RU: Привязать номера объектов фрагмента к массиву, избегая совпадений с другими фрагментами.
desktopDisPageIdentity = function(id, root, first) {
    var result = "-";
    if (id == "f0") {
        result = root;
    } else {
        if (id.charAt(0) == "o" && id.length <= 4 && _root.desktopWatchIdentity(id)) {
            result = "o" + (first + id.substr(1) * 1);
        }
    }
    return result;
};
