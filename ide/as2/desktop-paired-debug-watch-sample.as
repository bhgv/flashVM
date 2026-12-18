// Copyright (c) 2026 bhgv
// EN: Sample scope-qualified Watch paths and compare values across stops.
// RU: Снимать пути Watch с учётом области и сравнивать значения между остановками.


// EN: Anchor a path to its scope, independent of temporary snapshot object IDs.
// RU: Связать путь с областью независимо от временных номеров объектов.
desktopWatchScope = function(watch, path) {
    var frame = path.split("/")[0];
    var caption = watch.stack[frame.substr(1) * 1][0][3];
    var scope = watch.path + ":" + watch.unit + ":" + frame + ":" + caption + ":" + watch.functionName;
    if (watch.disRoot) {
        var module = watch.path || caption.split(" @")[0];
        scope = module + ":" + frame + ":" + watch.functionName;
    }
    if (watch.localEditor && path.indexOf("f0/746172676574") == 0 &&
        (path.length == 15 || path.charAt(15) == "/")) {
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
        while (!values && index >= 0) {
            var sample = watch.history[index];
            if (sample[1][scope] && (!watch.disStop || sample.disStop != watch.disStop)) {
                values = sample;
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
    var examined = _root.sampleDesktopWatchRemoved(watch, parent, path, caption);
    var fields = watch.parents[parent];
    var at = 0;
    while (at < fields.length && watch.samples < 384 + (watch.pageRows || 0) * 2) {
        var field = fields[at];
        var child = path + "/" + field[5];
        var label = _root.desktopWatchChildLabel(caption, field[3]);
        var scope = _root.desktopWatchScope(watch, child);
        var key = scope + "/" + child;
        var signature = field[2] + ":" + field[8];
        var priorSample = _root.desktopPreviousWatchScope(watch, scope);
        var previous = priorSample[0] || [];
        var prior = previous[key];
        watch.paths[child] = [field, label, scope];
        var indexed = watch.pathOrder.push(child);
        watch.values[key] = signature;
        watch.scopes[scope] = true;
        var knownParent = priorSample[2] && priorSample[2][scope + "/" + path];
        watch.changed[child] = (!!prior && prior != signature) || (!prior && !!knownParent);
        watch.samples = watch.samples + 1;
        var id = field[1];
        if (_root.desktopWatchIdentity(id) && level < 8 && ancestors.indexOf("|" + id + "|") < 0) {
            var sampled = _root.desktopSampleWatchPaths(watch, id, child, label, ancestors + id + "|", level + 1);
        }
        at = at + 1;
    }
};


// EN: Compare the new copied stop to the last stop. A running update leaves it intact.
// RU: Сравнить новую копию с предыдущей остановкой. Продолжение сохраняет копию.
sampleDesktopWatch = function(watch, sameStop) {
    if (!watch.pinned) {
        watch.pinned = [];
        watch.formats = [];
    }
    if (!watch.history) {
        watch.history = [];
    }
    if (sameStop) {
        var previous = watch.history.pop();
    } else {
        watch.serial = (watch.serial | 0) + 1;
    }
    watch.priorScopes = [];
    watch.scopes = [];
    watch.values = [];
    watch.groups = [];
    watch.removed = [];
    watch.removedChildren = [];
    watch.paths = [];
    watch.pathOrder = [];
    watch.changed = [];
    watch.samples = 0;
    var at = 0;
    while (at < watch.frames.length) {
        var frame = watch.frames[at];
        var copied = _root.desktopSampleWatchPaths(watch, frame, frame, "", "|", 0);
        at = at + 1;
    }
    if (watch.disRoot) {
        var rebound = _root.rebindDesktopDisWatchPins(watch);
    }
    var snapshot = [watch.values, watch.scopes, watch.groups];
    if (watch.disStop) {
        snapshot.disStop = watch.disStop;
        snapshot.disFrame = watch.disFrame;
        var index = watch.history.length - 1;
        var replaced = false;
        while (index >= 0 && !replaced) {
            var sample = watch.history[index];
            if (sample.disStop == watch.disStop && sample.disFrame == watch.disFrame) {
                var previous = watch.history.splice(index, 1);
                replaced = true;
            }
            index = index - 1;
        }
    }
    var recorded = watch.history.push(snapshot);
    if (watch.history.length > 8) {
        var retired = watch.history.shift();
    }
    watch.priorScopes = false;
    watch.sampled = true;
    watch.menu = false;
};


// EN: Spell an indexed member as part of its expression so it can also be found by source spelling.
// RU: Присоединить индекс напрямую, чтобы выражение находилось по записи в исходнике.
desktopWatchChildLabel = function(caption, name) {
    var label = name;
    if (caption) {
        var segment = _root.desktopWatchMemberLabel(name);
        label = caption + segment;
    }
    return label;
};
