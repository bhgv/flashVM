// Copyright (c) 2026 bhgv
// EN: Own one reusable open/save dialog and its exact completion target.
// RU: Владеть одним диалогом открытия/сохранения и точным получателем результата.


// EN: Return the workspace parent of a VFS path, including the root case.
// RU: Вернуть родительский каталог VFS, в том числе для корня.
desktopFileParent = function(path) {
    var components = path.split("/");
    var dropped = components.pop();
    var parent = components.join("/");
    if (!parent) {
        parent = "/";
    }
    return parent;
};


// EN: Join one listed name to a directory without changing the displayed name.
// RU: Соединить имя из списка с каталогом, не меняя показанное имя.
desktopFilePath = function(folder, name) {
    var slash = "/";
    if (!(folder.length - 1)) {
        slash = "";
    }
    return folder + slash + name;
};


// EN: Launch a chooser with the target label, initial path and completion callback.
// The optional swf flag shows the format choices for movie exports.
// RU: Открыть диалог с именем получателя, начальным путём и обработчиком результата.
// Флаг swf показывает варианты формата при экспорте фильма.
openDesktopFileDialog = function(title, target, save, initial, done, swf) {
    desktopFileSerial = desktopFileSerial + 1;
    var dialog = [];
    dialog.id = desktopFileSerial;
    dialog.serial = 0;
    dialog.title = title;
    dialog.target = target;
    dialog.save = save;
    dialog.done = done;
    dialog.swf = !!swf;
    dialog.uncompressed = false;
    dialog.retryStatus = "";
    dialog.rows = [];
    dialog.offset = 0;
    dialog.selected = 0 - 1;
    dialog.folder = desktopFileFolder;
    if (!dialog.folder) {
        dialog.folder = "/";
    }
    dialog.filename = "";
    dialog.filter = "";
    if (initial) {
        var parts = initial.split("/");
        if (save) {
            dialog.filename = parts[parts.length - 1];
        }
        if (Math.max(0, parts.length - 1)) {
            dialog.folder = _root.desktopFileParent(initial);
            if (dialog.folder.indexOf("/")) {
                dialog.folder = "/" + dialog.folder;
            }
        }
    }
    dialog.replaceName = !!dialog.filename;
    desktopFileDialog = dialog;
    var loaded = _root.loadDesktopFilePage(dialog, dialog.folder, 0);
};


// EN: Retire any outstanding directory read, then deliver the path and SWF format.
// RU: Завершить чтение каталога и передать выбранный путь и формат SWF.
finishDesktopFileDialog = function(path) {
    var dialog = desktopFileDialog;
    if (dialog.task) {
        var cancelled = dialog.task.cancel();
    }
    desktopFileDialog = false;
    var layer = desktopFront.getInstanceAtDepth(20);
    if (layer) {
        var removed = layer.removeMovieClip();
    }
    if (path) {
        desktopFileFolder = dialog.folder;
    }
    var completed = dialog.done(path, dialog.uncompressed);
    var shown = _root.presentDesktopEditor();
};


// EN: Route a file choice for the SVG operation that opened the dialog.
// RU: Передать выбранный файл операции SVG, которая открыла диалог.
openDesktopSVGFile = function(editor, title, action, identity, initial, save) {
    var titleField = editor.pane.getInstanceAtDepth(1);
    var swf = !action.indexOf("export");
    var opened = _root.openDesktopFileDialog(title, titleField.text, save, initial, function(path, uncompressed) {
        if (!!path * !editor.closed) {
            var submitted = _root.submitDesktopSceneEntry(editor, action, path, identity, uncompressed);
        }
    }, swf);
    desktopFileDialog.exclusive = save;
};


// EN: Use the Dis field reply for a file dialog requested by a document owner.
// RU: Ответить через поле Dis на запрос файлового диалога от владельца документа.
bindDesktopWorkspaceFile = function(initial) {
    if (!desktopFileDialog * !desktopField.pending) {
        var slot = initial[4];
        var active = desktopEditors[slot];
        if (desktopSVG[slot]) {
            active = desktopSVG[slot];
        }
        var title = "";
        if (active) {
            title = active.pane.getInstanceAtDepth(1).text;
        }
        var saving = !(initial[3] - 2);
        var purpose = "Open";
        if (saving) {
            purpose = "Save";
        }
        var opened = _root.openDesktopFileDialog(purpose, title, saving, initial[0], function(path) {
            var field = desktopField;
            if (field) {
                if (path) {
                    field.text = path;
                }
                field.pending = true;
                desktopEditorInputHeld = true;
                desktopFieldOutgoing = [field, !!path];
            }
        });
        desktopFileDialog.retryStatus = desktopField.fileProblem;
        desktopField.fileProblem = "";
    }
};


// EN: Allow another choice after the exact file request reports a failed operation.
// RU: Разрешить повторный выбор после отказа по данному файловому запросу.
refuseDesktopWorkspacePath = function(wire) {
    var file = desktopField;
    var ticket = ("0x" + wire.substr(29, 8)) * 1;
    if (!!file.fileTicket * !(file.fileTicket - ticket)) {
        file.fileProblem = wire.substr(53);
        file.pending = false;
        file.sent = false;
    }
};


// EN: Browse immediately and send the selected VFS path to the application owner.
// RU: Сразу открыть проводник и отправить выбранный путь владельцу приложения.
openDesktopWorkspaceFile = function() {
    var opened = _root.openDesktopFileDialog("Open", "", false, "", function(path) {
        if (path) {
            var sent = desktopChromeCommands.push([7, 0, path]);
        }
    });
};
