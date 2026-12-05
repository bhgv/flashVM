// Copyright (c) 2026 bhgv
// EN: Keep file navigation and the save basename on the dialog input owner.
// RU: Направлять навигацию и ввод имени владельцу файлового диалога.


// EN: Handle keyboard selection, filename input, Enter and Escape.
// RU: Обработать выделение клавишами, имя файла, Enter и Escape.
handleDesktopFileKey = function(kind, code, phase, text, control) {
    var dialog = desktopFileDialog;
    if (!(kind - 1) * !!phase * !(code - 27)) {
        var cancelled = _root.finishDesktopFileDialog(false);
    } else {
        if (!(kind - 1) * !!phase * !(code - 13) * !dialog.loading) {
            var chosen = _root.chooseDesktopFile(dialog);
        } else {
            var changed = false;
            if (!(kind - 1) * !!phase * !dialog.loading * (!(code - 38) + !(code - 40))) {
                dialog.selected = Math.max(0, Math.min(dialog.rows.length - 1,
                    dialog.selected + 1 - 2 * !(code - 38)));
                var row = dialog.rows[dialog.selected];
                if (dialog.save * !!row * !row[1]) {
                    dialog.filename = row[0];
                    dialog.replaceName = true;
                }
                changed = true;
            }
            if (dialog.save) {
                var name = dialog.filename;
                if (!(kind - 4) * !!text * !(text.indexOf("/") + 1) * !(text.indexOf("\n") + 1) *
                    !(text.indexOf("\r") + 1) * !(text.indexOf("\t") + 1)) {
                    if (dialog.replaceName) {
                        name = "";
                    }
                    dialog.filename = (name + text).substr(0, 256);
                    dialog.replaceName = false;
                    dialog.selected = 0 - 1;
                    changed = true;
                }
                if (!(kind - 1) * !!phase * (!(code - 8) + !(code - 46))) {
                    var removed = 1;
                    var last = name.charCodeAt(name.length - 1);
                    if (Math.max(0, last - 56319) * !Math.max(0, last - 57343)) {
                        removed = 2;
                    }
                    dialog.filename = name.substr(0, Math.max(0, name.length - removed));
                    if (dialog.replaceName) {
                        dialog.filename = "";
                    }
                    dialog.replaceName = false;
                    dialog.selected = 0 - 1;
                    changed = true;
                }
                if (!(kind - 1) * !!phase * !!control * !(code - 65)) {
                    dialog.replaceName = true;
                }
            }
            if (changed) {
                dialog.confirmName = false;
                dialog.status = "";
                var shown = _root.paintDesktopFileDialog();
            }
        }
    }
    return true;
};
