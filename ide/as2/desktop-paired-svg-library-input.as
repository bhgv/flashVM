// Copyright (c) 2026 bhgv
// EN: Dispatch the scene palette's library controls in document order.
// RU: Выполнять команды библиотеки палитры в порядке правок документа.


// EN: Apply a copied library command ID to its owning pane.
// RU: Применить скопированный ID команды библиотеки к её панели.
pressDesktopLibraryControls = function(editor, code) {
    var view = editor.frame[9];
    var library = view[3];
    var selected = _root.desktopSVGLibraryIndex(editor, library);
    if (code > desktopSVGSceneLibraryID && code <= desktopSVGSceneLibraryID + 16) {
        var chosen = _root.selectDesktopLibraryClip(editor, code - desktopSVGSceneLibraryID);
    }
    if (library.length && (code == 50 || code == 52)) {
        var delta = 0 - 1;
        if (code == 52) {
            delta = 1;
        }
        var index = Math.max(0, Math.min(library.length - 1, selected + delta));
        editor.libraryTap = false;
        var moved = _root.selectDesktopLibraryClip(editor, library[index][0]);
    }
    if (!(code - 53) * !editor.sceneImport) {
        var field = _root.openDesktopSVGFile(editor, "Import image", "import", 0, "", false);
    }
    if (!(code - 54) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGField(editor, 0, "Symbol name", "", "define", 65);
    }
    if (!(code - 58)) {
        var field = _root.openDesktopSVGField(editor, 0, "Group current layer as symbol", "", "groupDefine", 65);
    }
    if (library.length * Math.max(0, code - 54) * !Math.max(0, code - 57)) {
        var mode = ["place", "update", "assetRemove"][code - 55];
        var entry = library[selected];
        if (!(code - 57) * !!entry[3]) {
            var reviewed = _root.requestDesktopLibraryRemoval(editor, entry[0], entry[3]);
        } else {
            var queued = _root.queueDesktopScene(editor, mode, entry[0]);
        }
    }
    if (!(code - 59) + Math.max(0, code - 82) * !Math.max(0, code - 85)) {
        var clip = _root.pressDesktopLibraryClip(editor, code);
    }
};
