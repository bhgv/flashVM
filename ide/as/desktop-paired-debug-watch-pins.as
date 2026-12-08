// Copyright (c) 2026 bhgv
// EN: Sample Watch paths and keep pinned subfields across debugger stops.
// RU: Снимать значения путей Watch и хранить закреплённые поля между остановками.


// EN: Anchor a path to its scope, independent of temporary snapshot object IDs.
// RU: Связать путь с областью независимо от временных номеров объектов.
desktopWatchScope = function(watch, path) {
    var frame = path.split("/")[0];
    var caption = watch.stack[frame.substr(1) * 1][0][3];
    var scope = watch.path + ":" + watch.unit + ":" + frame + ":" + caption + ":" + watch.functionName;
    if (!!watch.localEditor * !path.indexOf("f0/746172676574") *
        (!(path.length - 15) + !(path.charCodeAt(15) - 47))) {
        scope = "target:" + Math.floor(watch.unit / 128);
    }
    return scope;
};


// EN: Use the latest comparable sample for this scope, even after stepping through a callee.
// RU: Использовать последний снимок этой области, в том числе после прохода через вызов.
desktopPreviousWatchScope = function(watch, scope) {
    var values = watch.priorScopes[scope];
    if (!values) {
        var index = watch.history.length - 1;
        while (!values * !Math.max(0, 0 - index)) {
            var sample = watch.history[index];
            if (sample[1][scope]) {
                values = sample[0];
            }
            index = index - 1;
        }
        if (!values) {
            values = [];
        }
        watch.priorScopes[scope] = values;
    }
    return values;
};


// EN: Index bounded descendant paths, following aliases and cutting ancestor cycles.
// RU: Индексировать ограниченное число путей, оставлять псевдонимы и обрывать циклы.
desktopSampleWatchPaths = function(watch, parent, path, caption, ancestors, level) {
    var fields = watch.parents[parent];
    var at = 0;
    while (Math.max(0, fields.length - at) * Math.max(0, 384 - watch.samples)) {
        var field = fields[at];
        var child = path + "/" + field[5];
        var label = field[3];
        if (caption) {
            label = caption + "." + label;
        }
        var scope = _root.desktopWatchScope(watch, child);
        var key = scope + "/" + child;
        var signature = field[2] + ":" + field[8];
        var previous = _root.desktopPreviousWatchScope(watch, scope);
        var prior = previous[key];
        watch.paths[child] = [field, label, scope];
        watch.values[key] = signature;
        watch.scopes[scope] = true;
        watch.changed[child] = !!prior * (!!prior.indexOf(signature) + !!(prior.length - signature.length)) +
            !prior * !!previous[scope + "/" + path];
        watch.samples = watch.samples + 1;
        var id = field[1];
        if (!!watch.parents[id] * Math.max(0, 8 - level) * !(ancestors.indexOf("|" + id + "|") + 1)) {
            var sampled = _root.desktopSampleWatchPaths(watch, id, child, label, ancestors + id + "|", level + 1);
        }
        at = at + 1;
    }
};


// EN: Compare the new copied stop to the last stop. A running update leaves it intact.
// RU: Сравнить новую копию с предыдущей остановкой. Продолжение сохраняет копию.
sampleDesktopWatch = function(watch) {
    if (!watch.pinned) {
        watch.pinned = [];
        watch.formats = [];
        watch.history = [];
    }
    watch.serial = (watch.serial | 0) + 1;
    watch.priorScopes = [];
    watch.scopes = [];
    watch.values = [];
    watch.paths = [];
    watch.changed = [];
    watch.samples = 0;
    var at = 0;
    while (Math.max(0, watch.frames.length - at)) {
        var frame = watch.frames[at];
        var copied = _root.desktopSampleWatchPaths(watch, frame, frame, "", "|", 0);
        at = at + 1;
    }
    var recorded = watch.history.push([watch.values, watch.scopes]);
    if (Math.max(0, watch.history.length - 8)) {
        var retired = watch.history.shift();
    }
    watch.priorScopes = false;
    watch.sampled = true;
    watch.menu = false;
};


// EN: Toggle one path in its original scope. A pin is a path, never a VM address.
// RU: Переключить путь в его области. Закрепление хранит путь, а не адрес VM.
toggleDesktopWatchPin = function(watch, path) {
    var current = watch.paths[path];
    var at = 0;
    var found = false;
    while (!found * Math.max(0, watch.pinned.length - at)) {
        var pin = watch.pinned[at];
        if (!pin[0].indexOf(path) * !(pin[0].length - path.length) *
            (!current + !pin[2].indexOf(current[2]) * !(pin[2].length - current[2].length))) {
            var removed = watch.pinned.splice(at, 1);
            found = true;
        }
        at = at + 1;
    }
    if (!found * !!current * Math.max(0, 32 - watch.pinned.length)) {
        var added = watch.pinned.push([path, current[1], current[2]]);
        watch.mode = 2;
        watch.top = 0;
    }
};


// EN: Mark only the exact path and scope as pinned.
// RU: Проверить закрепление точного пути и области.
desktopWatchIsPinned = function(watch, path) {
    var current = watch.paths[path];
    var at = 0;
    var found = false;
    while (!found * Math.max(0, watch.pinned.length - at)) {
        var pin = watch.pinned[at];
        found = !pin[0].indexOf(path) * !(pin[0].length - path.length) *
            (!current + !pin[2].indexOf(current[2]) * !(pin[2].length - current[2].length));
        at = at + 1;
    }
    return found;
};


// EN: Show each pin as a root, expandable in place even when it is a subfield.
// RU: Показать закрепления отдельными корнями, включая раскрываемые вложенные поля.
desktopPinnedWatchRows = function(watch, rows) {
    var at = 0;
    while (Math.max(0, watch.pinned.length - at)) {
        var pin = watch.pinned[at];
        var path = pin[0];
        var current = watch.paths[path];
        var field = ["", "-", "Unavailable", pin[1], ""];
        var branch = false;
        if (!!current * !current[2].indexOf(pin[2]) * !(current[2].length - pin[2].length)) {
            field = current[0].slice();
            field[3] = pin[1];
            branch = !!watch.parents[field[1]];
        }
        var expanded = branch * !!watch.open[path];
        var added = rows.push([field, path, 0, branch, expanded, false]);
        if (expanded) {
            var children = _root.desktopWatchChildren(watch, rows, field[1], path, "|" + field[1] + "|", 1);
        }
        at = at + 1;
    }
};
