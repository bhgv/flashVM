// Copyright (c) 2026 bhgv
// EN: Stage revision-bound compiler diagnostics for the editor that owns the source.
// RU: Подготовить диагностику конкретной ревизии для редактора-владельца исходника.


// EN: Attach an absolute Unicode span to the pane in the staged scene.
// RU: Привязать абсолютный диапазон Unicode к окну подготавливаемой сцены.
function stageDesktopDiagnostic() {
    if (desktopOpen && desktopWire.substr(29, 8) == desktopTicket && desktopWire.length > 85) {
        var oldMirror = desktopMirror;
        desktopMirror = ("0x" + desktopWire.substr(37, 8)) * 1;
        var resolved = _root.resolveDesktopMirror();
        desktopMirror = oldMirror;
        var pane = desktopMirrorSource;
        if (pane.body) {
            pane._desktopCompileMark = [("0x" + desktopWire.substr(53, 8)) * 1,
                ("0x" + desktopWire.substr(45, 8)) * 1, ("0x" + desktopWire.substr(61, 8)) * 1,
                ("0x" + desktopWire.substr(69, 8)) * 1, desktopWire.substr(85), desktopWire.substr(77, 8)];
        }
    }
}


// EN: Reveal a new compiler span once, then paint it against the worker's current viewport.
// RU: Один раз открыть новую позицию ошибки и затем рисовать её по текущему виду потока.
paintDesktopCompilerMark = function(editor) {
    var pane = editor.pane;
    var mark = pane._desktopCompileMark;
    var view = editor.frame;
    var current = false;
    if (mark && mark[0] == editor.base && view[6] == editor.synced) {
        var key = mark.join("/");
        if (editor.compileMarkKey != key) {
            editor.compileMarkKey = key;
            var queued = _root.queueDesktopEditorJob(editor, ["compilerDiagnostic", mark[2], mark[3], mark[1], view[6], key], false);
        }
        if (view[9] && view[9][2] == key) {
            current = view[9];
        }
    } else {
        editor.compileMarkKey = false;
    }
    var painted = _root.paintDesktopDiagnosticOverlay(editor, current, mark);
};
