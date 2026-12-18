// Copyright (c) 2026 bhgv
// EN: Handle directory navigation, row selection and explicit confirmation.
// RU: Обрабатывать навигацию, выделение строки и явное подтверждение.


// EN: Open the selected folder, choose the selected file or emit a save name.
// RU: Открыть выделенный каталог, выбрать файл или подтвердить имя сохранения.
chooseDesktopFile = function(dialog) {
    var row = dialog.rows[dialog.selected];
    if (row[1]) {
        var directory = _root.desktopFilePath(dialog.folder, row[0]);
        dialog.filter = "";
        var opened = _root.loadDesktopFilePage(dialog, directory, 0);
    } else {
        var name = row[0];
        if (dialog.save) {
            name = dialog.filename;
        }
        var valid = !!name * !(name.indexOf("/") + 1);
        var reserved = "|.|..|";
        valid = valid * !(reserved.indexOf("|" + name + "|") + 1);
        var path = _root.desktopFilePath(dialog.folder, name);
        if (valid * !Math.max(0, path.length - 256)) {
            var replaces = !!dialog.confirmName * !(dialog.confirmName.length - path.length) * !path.indexOf(dialog.confirmName);
            if (dialog.save * !replaces) {
                var checked = _root.checkDesktopSaveTarget(dialog, name, path);
            } else {
                var chosen = _root.finishDesktopFileDialog(path);
            }
        } else {
            dialog.status = "Choose a file or enter a valid filename.";
            var shown = _root.paintDesktopFileDialog();
        }
    }
};


// EN: Apply a matching button or row click inside the file dialog.
// RU: Обработать совпавший клик по кнопке или строке файлового диалога.
clickDesktopFile = function(dialog, hit) {
    if (dialog.edit) {
        if (!(hit - 24)) {
            var canceled = _root.cancelDesktopFileEdit(dialog);
        }
        if (!(hit - 25)) {
            var submitted = _root.submitDesktopFileEdit(dialog);
        }
    } else {
        if (Math.max(0, hit - 25) * !Math.max(0, hit - 28)) {
            var started = _root.beginDesktopFileEdit(dialog, hit - 25);
        } else {
            var browsed = _root.clickDesktopFileBrowse(dialog, hit);
        }
    }
};


// EN: Handle ordinary folder, page and file selection controls.
// RU: Обработать штатные кнопки каталога, страницы и выбора файла.
clickDesktopFileBrowse = function(dialog, hit) {
    if (!(hit - 20)) {
        dialog.filter = "";
        var loaded = _root.loadDesktopFilePage(dialog, "/", 0);
    }
    if (!(hit - 21)) {
        dialog.filter = "";
        var parent = _root.desktopFileParent(dialog.folder);
        var loaded = _root.loadDesktopFilePage(dialog, parent, 0);
    }
    if (!(hit - 22) * !!dialog.offset) {
        var loaded = _root.loadDesktopFilePage(dialog, dialog.folder, Math.max(0, dialog.offset - 9));
    }
    if (!(hit - 23) * dialog.more) {
        var loaded = _root.loadDesktopFilePage(dialog, dialog.folder, dialog.offset + 9);
    }
    if (!(hit - 24)) {
        var closed = _root.finishDesktopFileDialog(false);
    }
    if (!(hit - 25)) {
        var chosen = _root.chooseDesktopFile(dialog);
    }
    if ((!(hit - 29) + !(hit - 30)) * dialog.swf) {
        dialog.uncompressed = !(hit - 30);
        var shown = _root.paintDesktopFileDialog();
    }
    if (Math.max(0, hit - 39)) {
        var index = hit - 40;
        var row = dialog.rows[index];
        var now = hostInput.get("timeMs");
        var quick = !(dialog.selected - index) * !Math.max(0, now - dialog.pickedAt - 420) * !!dialog.pickedAt;
        dialog.selected = index;
        dialog.confirmName = false;
        dialog.pickedAt = now;
        if (dialog.save * !row[1]) {
            dialog.filename = row[0];
            dialog.replaceName = true;
        }
        if (quick) {
            var chosen = _root.chooseDesktopFile(dialog);
        } else {
            var shown = _root.paintDesktopFileDialog();
        }
    }
};


// EN: Capture the pointer for the modal layer. Button and list zones do not overlap.
// RU: Захватить указатель для модального слоя. Зоны кнопок и строк не пересекаются.
routeDesktopFilePointer = function(kind, code, phase, x, y) {
    var dialog = desktopFileDialog;
    var handled = false;
    if (dialog) {
        var panel = desktopFront.getInstanceAtDepth(20);
        if (!!panel * !(kind - 2) * !(code - 1)) {
            var local = [];
            local.x = x;
            local.y = y;
            var projected = panel.globalToLocal(local);
            var slot = Math.floor((local.y - 85) / panel.box[2]);
            var hit = panel.getChildDepthAtPoint(x, y);
            if (!Math.max(0, 9 - local.x) * !Math.max(0, local.x - panel.box[0] + 9) *
                !Math.max(0, 0 - slot) * Math.max(0, dialog.rows.length - slot)) {
                hit = 40 + slot;
            } else {
                if (Math.max(0, hit - 30) + Math.max(0, 20 - hit)) {
                    hit = 0;
                }
            }
            if (!(phase - 2)) {
                dialog.held = hit;
            }
            if (!(phase - 3)) {
                var held = dialog.held;
                dialog.held = 0;
                if (!!held * !(held - hit) * (!dialog.loading + !(hit - 24))) {
                    var clicked = _root.clickDesktopFile(dialog, hit);
                }
            }
        }
        if (!(kind - 3) * !dialog.loading * !dialog.edit) {
            var wheel = hostInput.get("wheel");
            if (wheel) {
                var paged = _root.clickDesktopFile(dialog, 22 + !!Math.max(0, 0 - wheel));
            }
        }
        handled = hostInput.accept();
    }
    return handled;
};
