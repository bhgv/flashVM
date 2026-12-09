// Copyright (c) 2026 bhgv
// EN: Refresh open attached source tabs and their history after a rebuilt target starts.
// RU: Обновить открытые вкладки и историю после запуска пересобранной подключённой VM.

desktopAttachedSources = []; // Virtual source snapshots admitted by the current attached VM.

// EN: Reset on a new snapshot batch or remember one exact copied workspace editor.
// RU: Начать новый набор либо сохранить точную копию редактора.
acceptDesktopAttachedSource = function(name, encoded) {
    if (name == "k") {
        desktopAttachedSources = [];
    } else {
        if (name.indexOf("k/") == 0) {
            var text = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(encoded), String);
            if (text.indexOf("k") == 0) {
                desktopAttachedSources[name.substr(1)] = [text.substr(1)];
            }
        }
    }
};


// EN: Prefer the running source snapshot to the workspace file for an attached view.
// RU: Для подключённого просмотра предпочесть снимок исполняемого исходника.
desktopDebuggerSource = function(group, path) {
    var source = false;
    if (!group.owner.avm1) {
        source = _root.desktopLocalDisSource(path);
    }
    return source || desktopAttachedSources[path];
};

// EN: Keep the current view and retire reads from older reloads.
// RU: Сохранить текущий вид и прекратить приём чтений прежней пересборки.
refreshDesktopAttachedTabs = function(group) {
    if (group) {
        var saved = _root.saveDesktopDebugVisit(group);
        var epoch = (group.reloadEpoch | 0) + 1;
        group.reloadEpoch = epoch;
        var started = _root.refreshDesktopAttachedTab(group, epoch, 0);
    }
};


// EN: Read each tab once on the ordinary source worker, with one job in flight.
// RU: Прочитать вкладки штатным потоком исходников по одному заданию.
refreshDesktopAttachedTab = function(group, epoch, index) {
    var tab = group.tabs[index];
    if (tab && group.reloadEpoch == epoch) {
        var local = _root.desktopDebuggerSource(group, tab[2]);
        if (local) {
            var updated = _root.syncDesktopAttachedTab(group, tab, local[0]);
            tab.loaded = true;
            var next = _root.refreshDesktopAttachedTab(group, epoch, index + 1);
        } else {
            var task = false;
            if (tab.embedded) {
                task = _root.readDesktopAttachedSWD(tab.embedded, _root.desktopFrameUTF8Text);
            } else {
                task = _root.readDesktopAttachedSource(tab[2], _root.desktopFrameUTF8Text);
            }
            var watched = task.onDone(function(reply) {
                if (group.reloadEpoch == epoch) {
                    if (!reply.status && reply.value && reply.value.indexOf("k") == 0) {
                        var updated = _root.syncDesktopAttachedTab(group, tab, reply.value.substr(1));
                    }
                    var next = _root.refreshDesktopAttachedTab(group, epoch, index + 1);
                }
            });
        }
    }
};


// EN: Remap the tab and history from the last displayed text before replacing it.
// RU: Перенести вкладку и историю по последнему показанному тексту перед заменой.
syncDesktopAttachedTab = function(group, tab, text) {
    var old = tab.text;
    if (text != old) {
        var draft = group.active;
        if (draft && draft.tab[0] == tab[0]) {
            var saved = _root.saveDesktopDebugVisit(group);
        }
        var before = old.split("\n");
        var after = text.split("\n");
        tab.position = _root.remapDesktopDebugVisit(tab.position, old, before, after);
        var visit = 0;
        while (visit < group.history.length) {
            var entry = group.history[visit];
            if (entry[0][0] == tab[0]) {
                entry[1] = _root.remapDesktopDebugVisit(entry[1], old, before, after);
            }
            visit = visit + 1;
        }
        tab.text = text;
        if (draft && draft.tab[0] == tab[0] && draft.task) {
            draft.debugText = text;
            var reset = _root.queueDesktopEditorJob(draft, ["syncDebugSource", text, tab.position], false);
        }
    }
};
