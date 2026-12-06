// Copyright (c) 2026 bhgv
// EN: Assemble and index a copied graph of stopped debugger values.
// RU: Собирать и индексировать копию графа значений отладчика.

desktopWatch = false; // Current graph and user expansion state / текущий граф и развёртка.
desktopWatchTransfer = false; // Partial view packet / незаконченная посылка интерфейса.
desktopWatchNavigation = false; // One source request at the observed stop / один переход для текущей остановки.
desktopWatchNavigationSerial = 0; // Discard superseded source replies / отсечь устаревшие ответы.


// EN: Accept only a bounded frame or object identity before using it as a key.
// RU: Допускать только ограниченный номер кадра или объекта как ключ.
desktopWatchIdentity = function(text) {
    var digits = "0123456789";
    var kind = text.substr(0, 1);
    var valid = (!kind.indexOf("f") + !kind.indexOf("o")) * !!Math.max(0, text.length - 1) *
        !Math.max(0, text.length - 4);
    var at = 1;
    while (valid * Math.max(0, text.length - at)) {
        valid = !!(digits.indexOf(text.substr(at, 1)) + 1);
        at = at + 1;
    }
    return valid;
};


// EN: Decode the target's counted hex preview and keep each value on one visual line.
// RU: Декодировать фрагмент hex и показывать каждое значение в одну строку.
desktopWatchText = function(text, limit) {
    var digits = "0123456789abcdef";
    var output = "";
    if (!limit) {
        limit = 80;
    }
    if (text.indexOf("-") * !Math.max(0, text.length - limit) * !(text.length % 2)) {
        var bytes = [];
        var at = 0;
        var valid = true;
        while (valid * Math.max(0, text.length - at)) {
            var hi = digits.indexOf(text.substr(at, 1));
            var lo = digits.indexOf(text.substr(at + 1, 1));
            valid = !!((hi + 1) * (lo + 1));
            if (valid) {
                var byte = hi * 16 + lo;
                var stored = bytes.push(byte * !!Math.max(0, byte - 31) + 32 * !Math.max(0, byte - 31));
            }
            at = at + 2;
        }
        if (valid) {
            var decoded = _root.desktopFrameUTF8Text(bytes, String);
            output = decoded.substr(1);
            if (decoded.indexOf("k")) {
                output = "0x" + text;
            }
        }
    }
    return output;
};


// EN: Build forward and incoming adjacency indexes from complete counted rows.
// RU: Построить индексы исходящих и входящих связей из полных строк с длиной.
desktopWatchIndex = function(watch, text) {
    watch.parents = [];
    watch.incoming = [];
    watch.frames = [];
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
            if (!parent.indexOf("f0") * !(parent.length - 2) * !field[3].indexOf("+")) {
                var name = watch.locals[field[3].substr(1)];
                if (name) {
                    field[3] = name;
                    field[6] = name;
                }
            }
            if (watch.avm1 * !parent.indexOf("f0") * !(parent.length - 2)) {
                field[6] = field[3];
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


// EN: Accept ordered fragments. Preserve pins and expansion paths across stops
// of the same target, and discard references as soon as the target resumes.
// RU: Принимать части по порядку, сохранять закрепления и развёртку при смене
// остановки одной VM и сразу удалять ссылки при продолжении.
recvDesktopWatch = function(wire) {
    var flags = ("0x" + wire.substr(29, 8)) * 1;
    var slot = flags & 15;
    var offset = ("0x" + wire.substr(37, 8)) * 1;
    var size = ("0x" + wire.substr(45, 8)) * 1;
    var part = wire.substr(53);
    if (!offset) {
        desktopWatchTransfer = [flags, size, ""];
    }
    var transfer = desktopWatchTransfer;
    if (!!transfer * !!slot * !Math.max(0, slot - 8) * !Math.max(0, size - 8192) *
        !(transfer[0] - flags) * !(transfer[1] - size) * !(transfer[2].length - offset) *
        !Math.max(0, offset + part.length - size)) {
        transfer[2] = transfer[2] + part;
        if (!(transfer[2].length - size)) {
            var watch = desktopWatch;
            if (!watch + !!(watch.slot - slot) + !!(flags & 64)) {
                var tasks = !!watch * !(watch.slot - slot) * !(watch.mode - 3);
                watch = [];
                watch.slot = slot;
                watch.open = [];
                watch.pins = [];
                watch.mode = 3 * tasks;
                watch.top = 0;
                desktopWatch = watch;
            }
            watch.ready = !!(flags & 32);
            watch.partial = !!(flags & 16);
            watch.focus = "";
            watch.selected = "";
            watch.symbol = "";
            watch.sourceNote = "";
            watch.mode = watch.mode * !!(watch.mode - 1);
            var retired = _root.retireDesktopWatchNavigation();
            var rows = _root.desktopWatchSource(watch, transfer[2], !!(flags & 128));
            var indexed = _root.desktopWatchIndex(watch, rows);
            desktopWatchTransfer = false;
            var pane = _root.desktopRootWindow(slot);
            var painted = _root.paintDesktopWatch();
            if (painted) {
                var shown = _root.presentDesktopEditor(pane, true);
            }
        }
    } else {
        desktopWatchTransfer = false;
    }
};


// EN: Materialize just the requested tree paths and cut cycles by ancestor identity.
// RU: Разворачивать только запрошенные пути, обрывая циклы по номерам предков.
desktopWatchChildren = function(watch, rows, key, path, ancestors, level) {
    var fields = watch.parents[key];
    var at = 0;
    while (Math.max(0, fields.length - at) * Math.max(0, 148 - rows.length) * Math.max(0, 296 - watch.visits)) {
        watch.visits = watch.visits + 1;
        var field = fields[at];
        var id = field[1];
        var cycle = !!(ancestors.indexOf("|" + id + "|") + 1);
        var branch = !!watch.parents[id] * !cycle * Math.max(0, 8 - level);
        var child = path + "/" + field[5];
        var open = branch * !!watch.open[child];
        if (!(watch.mode - 2)) {
            if (watch.pins[child]) {
                var added = rows.push([field, child, 0, false, false, cycle]);
            }
            open = branch;
        } else {
            var added = rows.push([field, child, level, branch, open, cycle]);
        }
        if (open) {
            var visited = _root.desktopWatchChildren(watch, rows, id, child, ancestors + id + "|", level + 1);
        }
        at = at + 1;
    }
};
