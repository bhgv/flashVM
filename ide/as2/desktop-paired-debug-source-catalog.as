// Copyright (c) 2026 bhgv
// EN: Install source tabs from a compiled local scene or an attached SWD index.
// RU: Создать вкладки из собранной сцены или указателя подключённого SWD.

desktopDebugCatalogTransfer = false; // Pending counted source index for the attached Watch view.


// EN: Name all authored units at launch using the same frame coordinates as SWL.
// RU: Заполнить вкладки при запуске с той же нумерацией кадров, что и SWL.
registerDesktopMovieSources = function(editor) {
    var group = editor.movieSourceGroup;
    if (!group) {
        group = _root.makeDesktopDebugTabs(editor, false);
        editor.movieSourceGroup = group;
    }
    var rows = editor.movieDebugManifest.split("\n");
    var at = 0;
    while (at < rows.length) {
        var row = rows[at];
        var end = row.indexOf(" ");
        var unit = row.substr(0, end) * 1;
        if (end > 0 && unit > 0) {
            var frame = unit & 127;
            var clip = unit >> 7;
            var label = "Stage";
            if (clip) {
                label = "MovieClip-" + clip;
            }
            var path = label + "/frame-" + frame + ".as";
            var language = "as2";
            if (editor.movieStandalone) {
                path = editor.movieSourceLabel;
                if (editor.movieSourcePaths) {
                    path = editor.movieSourcePaths[unit] || path;
                }
                language = editor.movieLanguage;
            }
            var tab = _root.desktopDebugTab(group, unit, path, language);
        }
        at = at + 1;
    }
    if (!group.active && group.tabs.length) {
        var opened = _root.visitDesktopDebugTab(group, group.tabs[0], 0, 0, false);
    }
};


// EN: Decode the target's paths and associate them with immutable source ranges.
// RU: Декодировать пути цели и связать их с диапазонами неизменяемых исходников.
acceptDesktopAttachedCatalog = function(watch, text) {
    var rows = text.split("\n");
    if (rows[0].indexOf("dis:") == 0) {
        var accepted = _root.acceptDesktopDisCatalog(watch, rows);
    } else {
        var accepted = _root.acceptDesktopSWDCatalog(watch, rows);
    }
};


// EN: Install embedded source ranges from a Flash SWD index.
// RU: Установить диапазоны встроенных исходников из таблицы SWD Flash.
acceptDesktopSWDCatalog = function(watch, rows) {
    var group = watch.sourceGroup;
    if (!group && rows.length > 2) {
        group = _root.makeDesktopDebugTabs(watch, true);
        watch.sourceGroup = group;
    }
    if (group) {
        watch.avm1 = true;
        var changed = group.catalogEpoch && group.catalogEpoch != rows[0];
        group.catalogEpoch = rows[0];
        var old = 0;
        while (old < group.tabs.length) {
            group.tabs[old].embedded = false;
            old = old + 1;
        }
        var index = 1;
        while (index < rows.length) {
            var fields = rows[index].split(" ");
            var path = _root.desktopWatchText(fields[0], 512);
            if (fields.length == 3 && path) {
                var language = "as2";
                var suffix = path.substr(path.length - 4);
                if (suffix == ".as1" || suffix == ".as3") {
                    language = suffix.substr(1);
                }
                var tab = _root.desktopDebugTab(group, 0, path, language);
                tab.embedded = [rows[0], fields[1] * 1, fields[2] * 1];
            }
            index = index + 1;
        }
        if (watch.sourceCatalogReload || changed) {
            watch.sourceCatalogReload = false;
            var refreshed = _root.refreshDesktopAttachedTabs(group);
        }
        if (!group.active && group.tabs.length) {
            var opened = _root.visitDesktopDebugTab(group, group.tabs[0], 0, 0, false);
        } else {
            var draft = group.active;
            if (draft.tab.embedded && !draft.task) {
                if (draft.check) {
                    var canceled = draft.check.cancel();
                }
                var loaded = _root.loadDesktopDebugTab(draft);
            }
            var painted = _root.paintDesktopDebugTabs(group.active);
            var shown = _root.presentDesktopEditor(group.active.pane);
        }
    }
};


// EN: Accept ordered source index fragments independently of Watch data.
// RU: Принимать части указателя исходников отдельно от данных Watch.
recvDesktopDebugCatalog = function(wire) {
    var offset = ("0x" + wire.substr(37, 8)) * 1;
    var limit = ("0x" + wire.substr(45, 8)) * 1;
    var part = wire.substr(53);
    if (!offset) {
        desktopDebugCatalogTransfer = [limit, ""];
    }
    var transfer = desktopDebugCatalogTransfer;
    if (transfer && transfer[0] == limit && transfer[1].length == offset &&
        limit <= 2097152 && offset + part.length <= limit) {
        transfer[1] = transfer[1] + part;
        if (transfer[1].length == limit) {
            desktopDebugCatalogTransfer = false;
            var accepted = _root.acceptDesktopAttachedCatalog(desktopWatch, transfer[1]);
        }
    } else {
        desktopDebugCatalogTransfer = false;
    }
};


// EN: Read an exact embedded source, rejecting ranges from an earlier image.
// RU: Прочитать встроенный исходник, отклонив диапазон от прежнего образа.
asinc function readDesktopAttachedSWD(item, decode) {
    var file = vfs.open("/debug-target/.debug-sources");
    var result = "";
    var header = file.read(Math.min(32, item[1]));
    var at = 0;
    var version = "";
    while (at < header.length && header[at] != 10) {
        version = version + String.fromCharCode(header[at]);
        at = at + 1;
    }
    if (at < header.length && version == item[0] && item[2] <= 262144) {
        var position = file.seek(item[1]);
        var data = [];
        var remaining = item[2];
        var valid = true;
        while (valid && remaining > 0) {
            var bytes = file.read(Math.min(4096, remaining));
            valid = bytes.length > 0 && bytes.length <= remaining;
            var index = 0;
            while (index < bytes.length) {
                data[data.length] = bytes[index];
                index = index + 1;
            }
            remaining = remaining - bytes.length;
        }
        if (valid && !remaining) {
            result = decode(data, String);
        }
    }
    var closed = file.close();
    return result;
}
