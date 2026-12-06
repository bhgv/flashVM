// Copyright (c) 2026 bhgv
// EN: Present a built-in member's context menu and help inside the IDE.
// RU: Показывать контекстное меню и справку члена библиотеки внутри IDE.


// EN: Remove the editor's transient context command and release its target.
// RU: Удалить временную контекстную команду и освободить её цель.
closeDesktopCodeHelp = function(editor, present) {
    var panel = editor.pane.getInstanceAtDepth(23);
    if (panel) {
        var removed = panel.removeMovieClip();
        editor.codeHelp = false;
        if (present) {
            var shown = _root.presentDesktopEditor(editor.pane);
        }
    }
};


// EN: Display the context command near the selected library row.
// RU: Показать контекстную команду рядом с выбранным членом библиотеки.
showDesktopCodeMenu = function(editor, entry, x, y) {
    var pane = editor.pane;
    var point = [];
    point.x = x;
    point.y = y;
    var local = pane.globalToLocal(point);
    var panel = pane.createEmptyMovieClip("codeHelp", 23);
    panel._x = Math.max(4, Math.min(pane._hitWidth - 116, point.x));
    panel._y = Math.max(22, Math.min(pane._hitHeight - 33, point.y));
    panel._hitWidth = 110;
    panel._hitHeight = 28;
    var skin = _root.paintDesktopSVGRect(panel, 0, 0, 110, 28, 3103585);
    var button = _root.paintDesktopSVGSceneButton(panel, 1, "Help", [3, 3, 104, 22], false);
    editor.codeHelp = [entry, true];
    var shown = _root.presentDesktopEditor(pane);
};


// EN: Show the selected fully qualified name, signature and supplied documentation.
// RU: Показать полное имя, сигнатуру и справочный текст выбранного члена.
showDesktopCodeHelp = function(editor, entry) {
    var pane = editor.pane;
    var origin = [];
    origin.x = 34;
    origin.y = 42;
    var placed = pane.localToGlobal(origin);
    var closed = _root.closeDesktopCodeHelp(editor, false);
    editor.helpNote = _root.openDesktopFloatingNote(false, entry[5], entry[3] + "\n\n" + entry[4],
        origin.x, origin.y, false);
};
