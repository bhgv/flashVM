// Copyright (c) 2026 bhgv
// EN: Present members that vanished between two complete copies of the same expression.
// RU: Показывать поля, исчезнувшие между двумя полными копиями одного выражения.


// EN: Compare only enumerated objects in the same scope. An alias still has its own source path.
// RU: Сравнивать только полностью перечисленные объекты одной области по пути выражения.
sampleDesktopWatchRemoved = function(watch, parent, path, caption) {
    var ordinal = parent.substr(1) * 1;
    if (parent.charAt(0) == "o" && ordinal >= 1 && ordinal <= 16 &&
        (watch.completeMask & (1 << (ordinal - 1)))) {
        var scope = _root.desktopWatchScope(watch, path);
        var key = scope + "/" + path;
        var current = watch.parents[parent] || [];
        watch.groups[key] = current;
        var old = _root.desktopPreviousWatchScope(watch, scope);
        var before = old[2] && old[2][key];
        if (before && before.length) {
            var compared = _root.collectDesktopWatchRemoved(watch, path, caption, scope, current, before);
        }
    }
};


// EN: Remember missing direct members and leave references out of their historical values.
// RU: Сохранить исчезнувшие непосредственные поля без ссылок в их прежних значениях.
collectDesktopWatchRemoved = function(watch, path, caption, scope, current, before) {
    var present = [];
    var at = 0;
    while (at < current.length) {
        present[current[at][5]] = true;
        at = at + 1;
    }
    var removed = [];
    var at = 0;
    while (at < before.length) {
        var field = before[at];
        if (!present[field[5]]) {
            var old = field.slice();
            old[1] = "-";
            var child = path + "/" + field[5];
            var label = _root.desktopWatchChildLabel(caption, field[3]);
            watch.removed[child] = [old, label, scope];
            var kept = removed.push(child);
        }
        at = at + 1;
    }
    if (removed.length) {
        watch.removedChildren[path] = removed;
    }
};


// EN: Append last-stop rows to an expanded object's rendered children, respecting its row budget.
// RU: Добавить прежние поля в раскрытый объект с учётом лимита строк.
appendDesktopWatchRemoved = function(watch, rows, path, level) {
    var removed = watch.removedChildren[path];
    var at = 0;
    while (at < removed.length && rows.length < 148 && watch.visits < 296) {
        var child = removed[at];
        var entry = watch.removed[child];
        var row = [entry[0], child, level, false, false, false];
        row.removed = true;
        var shown = rows.push(row);
        watch.visits = watch.visits + 1;
        at = at + 1;
    }
};

// EN: Distinguish an uncopied member from an absent value using the nearest sampled ancestor.
// RU: Отличить неполученное поле от отсутствующего по ближайшему снятому предку.
desktopWatchFieldOmitted = function(watch, path, scope) {
    var at = path.lastIndexOf("/");
    var parent = false;
    while (at > 0 && !parent) {
        var prefix = path.substr(0, at);
        parent = watch.paths[prefix];
        at = prefix.lastIndexOf("/");
    }
    var omitted = false;
    if (parent && parent[2] == scope && parent[0][2] == "object" && watch.partial) {
        var id = parent[0][1].substr(1) * 1;
        omitted = id <= 0 || !(watch.completeMask & (1 << (id - 1)));
    }
    return omitted;
};
