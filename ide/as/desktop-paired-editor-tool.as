// Copyright (c) 2026 bhgv
// EN: Apply source editing menu commands through the same local input queue.
// RU: Применять команды меню правки через ту же локальную очередь ввода.


desktopEditorToolKeys = []; // Editor key codes indexed by the Idetools command.
desktopEditorToolKeys[14] = 67;
desktopEditorToolKeys[15] = 88;
desktopEditorToolKeys[16] = 86;
desktopEditorToolKeys[23] = 90;
desktopEditorToolKeys[24] = 89;


// EN: Route a committed editor command to the active text editor or drawing.
// RU: Направить подтверждённую команду активному редактору текста или рисунка.
routeDesktopEditorTool = function(pending) {
    var editor = desktopEditors[desktopEditorActive];
    var handled = false;
    if (editor && pending && pending[0] == 1) {
        var tool = pending[1];
        // EN/RU: Idetools Undo and Redo / Undo и Redo из Idetools.
        if (tool == 23 || tool == 24) {
            var history = _root.queueDesktopEditorJob(editor, ["key", desktopEditorToolKeys[tool], true, false, ""], false);
            handled = true;
        }
        // EN/RU: Idedesktop CopySelection, CutSelection and PasteSelection.
        if (tool == 14 || tool == 15) {
            var copied = _root.queueDesktopEditorJob(editor, ["copy", tool == 15], false);
            handled = true;
        }
        if (tool == 16) {
            var pasted = _root.queueDesktopEditorJob(editor, ["paste"], false);
            handled = true;
        }
    }
    var drawing = desktopSVG[desktopSVGActive];
    if (!handled && drawing.frame && pending && pending[0] == 1) {
        var tool = pending[1];
        var key = desktopEditorToolKeys[tool];
        if (key) {
            handled = _root.desktopSVGKeyCode(drawing, key, true);
        }
    }
    return handled;
};
