// Copyright (c) 2026 bhgv
// EN: Read workspace directories on an AS worker without borrowing UI objects.
// RU: Читать каталоги рабочего пространства в потоке AS без объектов интерфейса.


// EN: Return one bounded page of copied names and directory flags. The worker
// owns the directory handle. Length prefixes preserve spaces and line breaks.
// RU: Вернуть страницу имён и признаков каталогов. Дескриптор принадлежит
// потоку. Префикс длины сохраняет пробелы и переводы строк.
asinc function readDesktopFilePage(path, offset, limit, filter) {
    var directory = vfs.opendir(path);
    var entry = directory.next_file();
    var matched = 0;
    var parts = [];
    while (!!entry * !Math.max(0, parts.length - limit)) {
        var name = entry.name;
        var lower = name.toLowerCase();
        if (!filter + !!(lower.indexOf(filter) + 1)) {
            if (!Math.max(0, offset - matched)) {
                var added = parts.push(name.length + ":" + (!!entry.directory * 1) + name);
            }
            matched = matched + 1;
        }
        entry = directory.next_file();
    }
    var closed = directory.close();
    var more = !!Math.max(0, parts.length - limit);
    return (more * 1) + parts.slice(0, limit).join("");
}


// EN: Copy a checked worker page into its still-current dialog.
// RU: Скопировать проверенную страницу потока в актуальный диалог.
loadDesktopFilePage = function(dialog, path, offset) {
    dialog.serial = dialog.serial + 1;
    var serial = dialog.serial;
    dialog.loading = true;
    dialog.confirmName = false;
    dialog.status = "Reading folder…";
    if (dialog.task) {
        var cancelled = dialog.task.cancel();
    }
    var task = _root.readDesktopFilePage(path, offset, 9, dialog.filter.toLowerCase());
    dialog.task = task;
    var watched = task.onDone(function(reply) {
        if (!!desktopFileDialog * !(dialog.id - desktopFileDialog.id) * !(dialog.serial - serial)) {
            dialog.task = false;
            dialog.loading = false;
            if (!reply.status * !!reply.value) {
                dialog.folder = path;
                dialog.offset = offset;
                dialog.more = reply.value.charAt(0) * 1;
                dialog.rows = _root.decodeDesktopFilePage(reply.value.substr(1));
                dialog.selected = 0 - 1;
                dialog.status = dialog.retryStatus;
                dialog.retryStatus = "";
                if (!!dialog.filter * !!dialog.rows.length) {
                    dialog.selected = 0;
                }
                if (dialog.chooseOnLoad * !!dialog.rows.length) {
                    var chosen = _root.chooseDesktopFile(dialog);
                }
                dialog.chooseOnLoad = false;
            } else {
                dialog.status = "Could not open this folder.";
            }
            var shown = _root.paintDesktopFileDialog();
        }
    });
    var shown = _root.paintDesktopFileDialog();
};


// EN: Decode the page's length-delimited records without changing name text.
// RU: Разобрать записи с длиной, не меняя текст имён.
decodeDesktopFilePage = function(text) {
    var rows = [];
    var at = 0;
    var valid = true;
    while (valid * Math.max(0, text.length - at)) {
        var separator = text.indexOf(":", at);
        var count = text.substring(at, separator) * 1;
        valid = Math.max(0, separator - at) * Math.max(0, count) * !Math.max(0, separator + 2 + count - text.length);
        if (valid) {
            var stored = rows.push([text.substr(separator + 2, count), !(text.charAt(separator + 1) - 1)]);
            at = separator + 2 + count;
        }
    }
    return rows;
};


// EN: Report exact-name presence in the selected directory before a save.
// RU: Проверить точное имя в выбранном каталоге перед сохранением.
asinc function inspectDesktopFileName(folder, name) {
    var directory = vfs.opendir(folder);
    var entry = directory.next_file();
    var found = 0;
    while (!!entry * !found) {
        var actual = entry.name;
        if (!(actual.length - name.length) * !actual.indexOf(name)) {
            found = 1 + !!entry.directory;
        } else {
            entry = directory.next_file();
        }
    }
    var closed = directory.close();
    return found;
}


// EN: Prompt for replacement only after confirming that the entry exists.
// RU: Запросить замену после подтверждения существования записи.
checkDesktopSaveTarget = function(dialog, name, path) {
    dialog.loading = true;
    dialog.status = "Checking filename…";
    var task = _root.inspectDesktopFileName(dialog.folder, name);
    dialog.task = task;
    var watched = task.onDone(function(reply) {
        if (!!desktopFileDialog * !(dialog.id - desktopFileDialog.id)) {
            dialog.task = false;
            dialog.loading = false;
            if (!reply.status * !(reply.value * 1)) {
                var saved = _root.finishDesktopFileDialog(path);
            } else {
                dialog.status = "Could not check the filename.";
                if (!reply.status) {
                    dialog.status = "A folder already has that name.";
                    if (!(reply.value - 1)) {
                        dialog.status = "Choose an unused filename.";
                        if (!dialog.exclusive) {
                            dialog.confirmName = path;
                            dialog.status = "A file already has that name. Replace it?";
                        }
                    }
                }
                var shown = _root.paintDesktopFileDialog();
            }
        }
    });
    var shown = _root.paintDesktopFileDialog();
};
