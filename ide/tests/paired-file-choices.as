// Copyright (c) 2026 bhgv
// EN: Select real entries and filenames in the paired file dialog sequence.
// RU: Выбирать реальные записи и имена в тесте парного файлового диалога.


// EN: Navigate the displayed dialog and reopen a different SVG without typing a path.
// RU: Перейти по доступным каталогам и открыть другой SVG без ввода пути.
dialogTestFiles = function(editor, step) {
    var handled = false;
    var dialog = desktopFileDialog;
    var ready = !!dialog * !dialog.loading;
    if (!(step - 3) * ready * !!dialog.save) {
        var row = _root.dialogFindRow(dialog.rows, "Copies");
        if (row) {
            var selected = _root.clickDesktopFile(dialog, row);
            var opened = _root.chooseDesktopFile(dialog);
            handled = true;
        } else {
            if (dialog.more) {
                var next = _root.clickDesktopFile(dialog, 23);
            }
        }
    }
    if (!(step - 4) * ready * !dialog.folder.indexOf("/Copies")) {
        var named = _root.handleDesktopFileKey(4, 0, 0, "Copy.svg", false);
        var saved = _root.dialogPress(desktopFront.getInstanceAtDepth(20), 25, true);
        handled = true;
    }
    if (!(step - 5) * !dialog * !desktopField * !desktopFieldOutgoing) {
        var opened = _root.dialogShelf(1);
        handled = true;
    }
    if (!(step - 6) * ready * !dialog.save) {
        var home = _root.dialogPress(desktopFront.getInstanceAtDepth(20), 20, true);
        handled = true;
    }
    if (!(step - 7) * ready * !(dialog.folder.length - 1)) {
        var row = _root.dialogFindRow(dialog.rows, "drawing.svg");
        if (row) {
            var selected = _root.clickDesktopFile(dialog, row);
            var opened = _root.dialogPress(desktopFront.getInstanceAtDepth(20), 25, true);
            handled = true;
        } else {
            if (dialog.more) {
                var next = _root.clickDesktopFile(dialog, 23);
            }
        }
    }
    if (!(step - 8) * !dialog * !desktopField * !desktopFieldOutgoing) {
        var source = desktopEditors[4];
        var reopened = desktopSVG[desktopSVGActive];
        var title = reopened.pane.getInstanceAtDepth(1).text;
        if (!!source.frame * !!reopened.frame * !title.indexOf("/drawing.svg")) {
            var focused = _root.focusDesktopSource(source);
            var typed = _root.queueDesktopEditorJob(source, ["key", 0, false, false, "saved from editor four"], false);
            handled = true;
        }
    }
    if (!(step - 9) * !(desktopEditorActive - 4) * !desktopFocusFlight *
        !desktopEditors[4].pending * !desktopEditors[4].queue.length) {
        var saved = _root.dialogShelf(27);
        handled = true;
    }
    if (!(step - 10) * ready * !!dialog.save * !!(dialog.target.indexOf("Editor 4") + 1)) {
        var row = _root.dialogFindRow(dialog.rows, "Copies");
        if (row) {
            var selected = _root.clickDesktopFile(dialog, row);
            var opened = _root.chooseDesktopFile(dialog);
            handled = true;
        } else {
            if (dialog.more) {
                var next = _root.clickDesktopFile(dialog, 23);
            }
        }
    }
    if (!(step - 11) * ready * !dialog.folder.indexOf("/Copies")) {
        var named = _root.handleDesktopFileKey(4, 0, 0, "Source.txt", false);
        var saved = _root.dialogPress(desktopFront.getInstanceAtDepth(20), 25, true);
        handled = true;
    }
    return handled;
};


// EN: Wait until both the editing queue and display owner acknowledge each action.
// RU: Дождаться каждого подтверждения очереди редактирования и владельца окна.
onTerminalEvent = function() {
    var delay = _root.dialogStock();
    var editor = desktopSVG[1];
    var dispatching = !!Math.max(0, dialogStep - 2);
    var ready = dispatching + !!editor.frame * !editor.pending * !editor.queue.length;
    if (desktopReady * ready * !desktopOutgoing) {
        var step = dialogStep;
        var handled = false;
        if (Math.max(0, 3 - step)) {
            handled = _root.dialogTestStage(editor, step);
        } else {
            if (Math.max(0, 12 - step)) {
                handled = _root.dialogTestFiles(editor, step);
            } else {
                handled = _root.dialogTestDispatch(step);
            }
        }
        if (handled) {
            dialogStep = dialogStep + 1;
            delay = 0;
        }
    }
    if (Math.max(0, 17 - dialogStep)) {
        delay = 15;
    }
    return delay;
};
