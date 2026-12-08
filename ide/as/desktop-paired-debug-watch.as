// Copyright (c) 2026 bhgv
// EN: Assemble and index a copied graph of stopped debugger values.
// RU: Собирать и индексировать копию графа значений отладчика.

desktopWatch = false; // Current graph and user expansion state / текущий граф и развёртка.
desktopWatchTransfer = false; // Partial view packet / незаконченная посылка интерфейса.


// EN: Accept only a bounded frame or object identity before using it as a key.
// RU: Допускать только ограниченный номер кадра или объекта как ключ.
desktopWatchIdentity = function(text) {
    var digits = "0123456789";
    var kind = text.substr(0, 1);
    var valid = (kind == "f" || kind == "o") && text.length > 1 && text.length <= 4;
    var at = 1;
    while (valid && at < text.length) {
        valid = digits.indexOf(text.substr(at, 1)) >= 0;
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
    if (text.indexOf("-") != 0 && text.length <= limit && (text.length & 1) == 0) {
        var bytes = [];
        var at = 0;
        var valid = true;
        while (valid && at < text.length) {
            var hi = digits.indexOf(text.substr(at, 1));
            var lo = digits.indexOf(text.substr(at + 1, 1));
            valid = hi >= 0 && lo >= 0;
            if (valid) {
                var byte = (hi << 4) | lo;
                var stored = bytes.push(Math.max(32, byte));
            }
            at = at + 2;
        }
        if (valid) {
            var decoded = _root.desktopFrameUTF8Text(bytes, String);
            output = decoded.substr(1);
            if (decoded.indexOf("k") != 0) {
                output = "0x" + text;
            }
        }
    }
    return output;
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
    if (transfer && slot >= 1 && slot <= 8 && size >= 0 && size <= 8192 &&
        transfer[0] == flags && transfer[1] == size && transfer[2].length == offset &&
        offset + part.length <= size) {
        transfer[2] = transfer[2] + part;
        if (transfer[2].length == size) {
            var watch = desktopWatch;
            if (!watch || watch.slot != slot || (flags & 64)) {
                var mode = 0;
                if (watch && watch.slot == slot && watch.mode == 3) {
                    mode = 3;
                }
                var retired = _root.hideDesktopDebugTabs(watch.sourceGroup, false);
                watch = [];
                watch.slot = slot;
                watch.open = [];
                watch.mode = mode;
                watch.top = 0;
                desktopWatch = watch;
            }
            var selected = _root.selectDesktopWatchSample(watch, desktopDebugTask, desktopDebugTaskRows);
            if (desktopDebugTip && desktopDebugTip.editor.debugGroup.remote) {
                var tip = _root.clearDesktopDebugTip();
            }
            if (desktopDebugSourceMenu && desktopDebugSourceMenu.editor.debugGroup.remote) {
                var menu = _root.clearDesktopDebugSourceMenu();
            }
            watch.ready = !!(flags & 32);
            watch.partial = !!(flags & 16);
            watch.menu = false;
            if (watch.ready) {
                watch.focus = "";
                if (watch.mode != 2) {
                    watch.selected = "";
                }
                watch.symbol = "";
                watch.sourceNote = "";
                if (watch.mode == 1) {
                    watch.mode = 0;
                }
                var rows = _root.desktopWatchSource(watch, transfer[2], !!(flags & 128));
                var indexed = _root.desktopWatchIndex(watch, rows);
                var sampled = _root.sampleDesktopWatch(watch);
            }
            if (flags & 256) {
                if (watch.avm1) {
                    watch.sourceCatalogReload = true;
                } else {
                    var refreshed = _root.refreshDesktopAttachedTabs(watch.sourceGroup);
                }
            }
            var followed = _root.followDesktopAttachedSource(watch);
            var refreshed = _root.refreshDesktopAttachedMovie(desktopAttachedMovie);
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
    while (at < fields.length && rows.length < 148 && watch.visits < 296) {
        watch.visits = watch.visits + 1;
        var field = fields[at];
        var id = field[1];
        var cycle = ancestors.indexOf("|" + id + "|") >= 0;
        var child = path + "/" + field[5];
        var branch = (watch.parents[id] || watch.removedChildren[child]) && !cycle && level < 8;
        var open = branch && !!watch.open[child];
        var added = rows.push([field, child, level, branch, open, cycle]);
        if (open) {
            var visited = _root.desktopWatchChildren(watch, rows, id, child, ancestors + id + "|", level + 1);
        }
        at = at + 1;
    }
    var historical = _root.appendDesktopWatchRemoved(watch, rows, path, level);
};
