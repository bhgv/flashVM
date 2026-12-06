// Copyright (c) 2026 bhgv
// EN: Exercise reference menu timing and library insertion in the real source pane.
// RU: Проверить задержку справочного меню и вставку из библиотеки в штатном редакторе.


// EN: Arm the same timer as a stationary touch on the selected library row.
// RU: Запустить тот же таймер, что у неподвижного касания выбранной строки библиотеки.
testCodeLibraryHold = function(editor) {
    var closed = _root.closeDesktopCodeHelp(editor, true);
    var point = [];
    point.x = 14;
    point.y = 25;
    var mapped = editor.pane.codeShelf.localToGlobal(point);
    var held = _root.holdDesktopCodeShelfRow(editor, editor.codeRows[codeTestLibraryRow][0], point.x, point.y);
};


// EN: Verify the held-touch menu, then single-select and double-click the library name.
// RU: Проверить меню при удержании, затем выбор и вставку имени двойным кликом.
testCodeLibraryInsert = function(editor) {
    if (!(codeTestStep - 5) * !!editor.codeHelp[1]) {
        var closed = _root.closeDesktopCodeHelp(editor, true);
        var selected = _root.chooseDesktopCodeShelfRow(editor, codeTestLibraryRow, 14, 100);
        if (!(editor.codeSelected - codeTestLibraryRow) * (editor.frame[2].indexOf("return support;") + 1)) {
            var inserted = _root.chooseDesktopCodeShelfRow(editor, codeTestLibraryRow, 14, 200);
            codeTestStep = 6;
        }
    }
    if (!(codeTestStep - 6)) {
        var name = editor.codeRows[codeTestLibraryRow][0][0];
        if (editor.frame[2].indexOf("return support" + name + ";") + 1) {
            codeTestStep = 7;
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        }
    }
};
