// Copyright (c) 2026 bhgv
// EN: Present and send workspace edits from either mode of the same chooser.
// RU: Показывать и отправлять изменения файлов из обоих режимов проводника.


// EN: Reserve a selected entry or the displayed folder without editing the save name.
// RU: Зафиксировать выделенную запись или показанный каталог, сохранив имя сохранения.
beginDesktopFileEdit = function(dialog, action) {
    var row = dialog.rows[dialog.selected];
    if (!dialog.loading * !dialog.edit * (!(action - 1) + !!row)) {
        var path = dialog.folder;
        var name = "";
        var label = "Name for the new folder";
        if (action - 1) {
            path = _root.desktopFilePath(dialog.folder, row[0]);
            name = row[0];
            label = "Rename " + name;
            if (!(action - 3)) {
                label = "Delete " + name + "?";
            }
        }
        dialog.edit = [action, path, name, label];
        dialog.replaceEditName = !!name;
        dialog.status = label;
        var shown = _root.paintDesktopFileDialog();
    }
};


// EN: Return from the name or delete prompt to the same folder and selection.
// RU: Вернуться из запроса имени или удаления к прежнему каталогу и выделению.
cancelDesktopFileEdit = function(dialog) {
    if (!dialog.editPending) {
        dialog.edit = false;
        dialog.status = "";
        var shown = _root.paintDesktopFileDialog();
    }
};


// EN: Count Unicode scalars for the receiving Limbo path split.
// RU: Сосчитать символы Unicode для разделения пути в Limbo.
countDesktopFilePath = function(path) {
    var at = 0;
    var count = 0;
    while (Math.max(0, path.length - at)) {
        var word = path.charCodeAt(at);
        count = count + 1 - (!Math.max(0, 56320 - word) * !Math.max(0, word - 57343));
        at = at + 1;
    }
    return count;
};


// EN: Submit one explicit file operation while the dialog holds its original target.
// RU: Отправить одну явную файловую команду с удержанием исходной цели диалога.
submitDesktopFileEdit = function(dialog) {
    var edit = dialog.edit;
    var name = edit[2];
    var remove = !(edit[0] - 3);
    if (remove) {
        name = "";
    }
    var reserved = !(name.length - 1) * !name.indexOf(".") + !(name.length - 2) * !name.indexOf("..");
    var valid = remove + !!name * !(name.indexOf("/") + 1) * !reserved;
    if (!dialog.editPending * valid) {
        var length = _root.countDesktopFilePath(edit[1]);
        desktopFileEditOutgoing = "fvd1:000000010000000100010037" + _root.desktopEditorWord(dialog.id) +
            _root.desktopEditorWord(edit[0]) + _root.desktopEditorWord(length) + edit[1] + name;
        dialog.editPending = true;
        dialog.loading = true;
        dialog.status = "Working…";
        var shown = _root.paintDesktopFileDialog();
    } else {
        if (!valid) {
            dialog.status = "Enter a valid filename.";
            var shown = _root.paintDesktopFileDialog();
        }
    }
};


// EN: Complete only the matching chooser session and refresh its folder after success.
// RU: Завершить только совпавший сеанс проводника и обновить его каталог при успехе.
acknowledgeDesktopFileEdit = function(wire) {
    var dialog = desktopFileDialog;
    var id = ("0x" + wire.substr(29, 8)) * 1;
    if (!!dialog.editPending * !(dialog.id - id)) {
        var status = wire.substr(53);
        dialog.editPending = false;
        dialog.loading = false;
        if (status) {
            dialog.status = status;
            var shown = _root.paintDesktopFileDialog();
        } else {
            var edit = dialog.edit;
            var row = dialog.rows[dialog.selected];
            if (!!row * !dialog.filename.indexOf(row[0]) * !(dialog.filename.length - row[0].length)) {
                if (!(edit[0] - 2)) {
                    dialog.filename = edit[2];
                }
                if (!(edit[0] - 3)) {
                    dialog.filename = "";
                }
            }
            dialog.edit = false;
            dialog.confirmName = false;
            var loaded = _root.loadDesktopFilePage(dialog, dialog.folder, 0);
        }
    }
};


// EN: Edit the operation's own basename, keeping the browse/save state separate.
// RU: Редактировать имя команды независимо от состояния открытия и сохранения.
handleDesktopFileEditKey = function(dialog, kind, code, phase, text, control) {
    var command = !(kind - 1) * !!phase;
    var edit = dialog.edit;
    if (!dialog.editPending) {
        if (command * !(code - 27)) {
            var canceled = _root.cancelDesktopFileEdit(dialog);
        }
        if (command * !(code - 13)) {
            var submitted = _root.submitDesktopFileEdit(dialog);
        }
        if (!!(edit[0] - 3)) {
            var name = edit[2];
            var changed = false;
            if (!(kind - 4) * !!text * !(text.indexOf("/") + 1) * !(text.indexOf("\n") + 1) * !(text.indexOf("\r") + 1)) {
                if (dialog.replaceEditName) {
                    name = "";
                }
                edit[2] = (name + text).substr(0, 256);
                changed = true;
            }
            if (command * (!(code - 8) + !(code - 46))) {
                var last = name.charCodeAt(name.length - 1);
                var count = 1 + !Math.max(0, 56320 - last) * !Math.max(0, last - 57343);
                edit[2] = name.substr(0, Math.max(0, name.length - count) * !dialog.replaceEditName);
                changed = true;
            }
            if (changed) {
                dialog.replaceEditName = false;
                dialog.status = edit[3];
                var shown = _root.paintDesktopFileDialog();
            }
            if (command * control * !(code - 65)) {
                dialog.replaceEditName = true;
            }
        }
    }
    return true;
};
