// Copyright (c) 2026 bhgv
// EN: Show library definitions in rows keyed by their document asset slots.
// RU: Показывать определения библиотеки строками с номерами ресурсов документа.


// EN: Return the trackable type of entry from the document's library projection.
// RU: Вернуть отображаемый тип записи из снимка библиотеки документа.
desktopSVGLibraryType = function(entry) {
    var type = "Graphic";
    if (entry[2] == "b") {
        type = "Bitmap";
    }
    if (entry[3]) {
        type = "MovieClip";
    }
    return type;
};


// EN: Paint the library's visible slice with stable selection and the selected entry's controls.
// RU: Нарисовать видимую часть библиотеки, устойчивый выбор и команды выбранной записи.
paintDesktopSVGLibrary = function(editor, panel, width, view) {
    var entries = view[3];
    var selected = _root.selectedDesktopLibraryEntry(editor);
    var typeColumn = Math.floor(width * 0.70);
    var header = _root.paintDesktopSVGListHeader(editor, panel, width, ["Name", "Type"], [0, typeColumn]);
    var first = editor.sceneListTop[3];
    var row = 0;
    while (row < editor.scenePalette.listRows && first + row < entries.length) {
        var entry = entries[first + row];
        var item = _root.paintDesktopSVGListRow(panel, desktopSVGSceneLibraryID + entry[0], row, width, entry[0] == selected[0]);
        var label = entry[1];
        if (entry[4]) {
            label = label + " · " + entry[4];
        }
        var name = _root.paintDesktopSVGListText(item, 1, label, 6, typeColumn - 8, 2504237);
        var kind = _root.paintDesktopSVGListText(item, 2, _root.desktopSVGLibraryType(entry), typeColumn + 6, width - typeColumn - 8, 2504237);
        row = row + 1;
    }
    if (!entries.length) {
        var empty = panel.createEmptyMovieClip("emptyLibrary", 1221);
        empty._y = desktopSVGSceneRowTop;
        var notice = _root.paintDesktopSVGListText(empty, 1, "Library empty", 6, width - 8, 2504237);
    }
    var y = editor.scenePalette.sceneFooter - 40;
    var commands = _root.paintDesktopSVGSceneRow(panel, y, width, [53, 54, 58, 55, 56, 57],
        ["Import", "Symbol", "Group", "Place", "Update", "Delete"]);
    var edit = "Edit";
    if (view[12] && selected[0] == view[12]) {
        edit = "Done";
    }
    var controls = _root.paintDesktopSVGSceneRow(panel, y + 20, width, [59, 83, 84, 85],
        [edit, "Code", "Rename", "ID"]);
};
