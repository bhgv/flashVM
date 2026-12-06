// Copyright (c) 2026 bhgv
// EN: Open differently typed files from the same shelf, including from the console.
// RU: Открывать файлы разных типов с одной полки, в том числе из консоли.

dialogAs3Slot = 0; // EN/RU: Opened source slot / ячейка открытого исходника.


// EN: Select the directory entry and use the confirm button of the skinned dialog.
// RU: Выбрать запись каталога и подтвердить штатной кнопкой оформленного диалога.
dialogOpenNamed = function(name) {
    var dialog = desktopFileDialog;
    var panel = desktopFront.getInstanceAtDepth(20);
    var row = _root.dialogFindRow(dialog.rows, name);
    var result = false;
    if (!!dialog * !dialog.loading * !dialog.save * !!panel.getInstanceAtDepth(0)._hitWidth) {
        if (dialog.folder.length - 1) {
            var home = _root.dialogPress(panel, 20, true);
        } else {
            if (row) {
                var selected = _root.clickDesktopFile(dialog, row);
                var opened = _root.dialogPress(panel, 25, true);
                result = true;
            } else {
                if (!dialog.filter) {
                    var filtered = _root.handleDesktopFileKey(4, 0, 0, name, false);
                }
            }
        }
    }
    return result;
};


// EN: Confirm extension-based dispatch and independent live source buffers.
// RU: Проверить выбор редактора по расширению и независимость буферов.
dialogTestDispatch = function(step) {
    var handled = false;
    var idle = !desktopFileDialog * !desktopField * !desktopFieldOutgoing;
    if (!(step - 12) * idle) {
        var table = _root.desktopLayer(desktopFront, 2);
        var focused = _root.mirrorDesktopLocalFocus(table.item2, 2);
        var opened = _root.dialogShelf(1);
        handled = true;
    }
    if (!(step - 13)) {
        handled = _root.dialogOpenNamed("Example.AS3");
    }
    var editor = desktopEditors[desktopEditorActive];
    if (!(step - 14) * idle * !!editor.frame * !editor.path.indexOf("/Example.AS3") *
        !editor.language.indexOf("as3") * !editor.frame[2].indexOf("var example:int")) {
        dialogAs3Slot = editor.slot;
        var opened = _root.dialogShelf(1);
        handled = true;
    }
    if (!(step - 15)) {
        handled = _root.dialogOpenNamed("Other.SVG");
    }
    var drawing = desktopSVG[desktopSVGActive];
    var title = drawing.pane.getInstanceAtDepth(1).text;
    var previous = desktopEditors[dialogAs3Slot];
    if (!(step - 16) * idle * !!drawing.frame * !title.indexOf("/Other.SVG") * !!desktopSVG[1].frame *
        !!previous.frame * !previous.frame[2].indexOf("var example:int")) {
        var quit = _root.dialogShelf(7);
        handled = true;
    }
    return handled;
};
