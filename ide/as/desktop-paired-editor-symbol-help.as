// Copyright (c) 2026 bhgv
// EN: Present a built-in member's context menu and help inside the IDE.
// RU: Показывать контекстное меню и справку члена библиотеки внутри IDE.


// EN: Remove the editor's transient help or menu clip and release its target.
// RU: Удалить временный клип справки или меню и освободить его цель.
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
    var width = Math.min(390, pane._hitWidth - 12);
    var height = Math.min(158, pane._hitHeight - 30);
    var panel = pane.createEmptyMovieClip("codeHelp", 23);
    panel._x = Math.max(5, Math.floor((pane._hitWidth - width) / 2));
    panel._y = Math.max(24, Math.floor((pane._hitHeight - height) / 2));
    panel._hitWidth = width;
    panel._hitHeight = height;
    var skin = _root.drawDesktopChromeItem(panel, 1, 1, [0, 0, width, height], 4, "", true);
    var title = _root.desktopCodeText(panel, "caption", 2, 8, 3, width - 40, 20, 16777215);
    title.text = entry[5];
    var details = _root.desktopCodeText(panel, "details", 3, 8, 27, width - 16, height - 31, 2107702);
    details.multiline = true;
    details.wordWrap = true;
    details.text = entry[3] + "\n\n" + entry[4];
    var close = _root.paintDesktopSVGSceneButton(panel, 4, "×", [width - 27, 3, 24, 19], false);
    editor.codeHelp = [entry, false];
    var shown = _root.presentDesktopEditor(pane);
};
