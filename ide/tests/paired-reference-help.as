// Copyright (c) 2026 bhgv
// EN: Probe the live reference controls and persistent query suggestions in DesktopIDE.
// RU: Проверить управление справкой и сохранённые подсказки в DesktopIDE.

referenceTestStock = onTerminalEvent; // Normal IDE turn / штатный такт IDE.
referenceTestDone = false;           // One probe per uploaded movie / одна проверка на ролик.


// EN: Press a real reference toolbar control at its global position.
// RU: Нажать на реальную кнопку справки в её глобальной позиции.
referenceTestPress = function(note, depth) {
    var button = note.pane.referenceBar.getInstanceAtDepth(depth);
    var point = [];
    point.x = 9;
    point.y = 7;
    var mapped = button.localToGlobal(point);
    return _root.pressDesktopReference(note, point.x, point.y);
};


// EN: Copy the constructor syntax and show its original scalar text in the editor clipboard.
// RU: Скопировать синтаксис конструктора и проверить исходный текст в буфере редактора.
referenceTestCopy = function(note) {
    var visit = note.reference.history[0];
    var links = visit.pages[0].links;
    var at = 0;
    var found = false;
    while (!found * Math.max(0, links.length - at)) {
        var link = links[at];
        if (!link[2].indexOf("copy-code")) {
            var copied = _root.followDesktopReference(note, link);
            found = !desktopEditorClipboard.indexOf("new TextFormat(") *
                !!(desktopEditorClipboard.indexOf("\n") + 1);
        }
        at = at + 1;
    }
    return found;
};


// EN: Enter a mixed-case query, check the two suggestion sources and restore the old scroll position.
// RU: Ввести запрос со смешанным регистром, проверить два источника и восстановить прокрутку.
referenceTestSearch = function(note) {
    var original = Math.min(3, note.pane.details.maxscroll);
    note.pane.details.scroll = original;
    var opened = _root.referenceTestPress(note, 5);
    var past = desktopReferenceQueries.join("|");
    var typed = _root.handleDesktopReferenceKey(4, 0, 1, "getUrl", false);
    var suggestions = note.reference.suggestions.join("|");
    var submitted = _root.handleDesktopReferenceKey(1, 13, 1, "", false);
    var article = note.pane.details.text;
    var back = _root.referenceTestPress(note, 1);
    var restored = !(note.pane.details.scroll - original);
    var forward = _root.referenceTestPress(note, 2);
    var passed = opened * typed * submitted * back * restored * forward *
        !!(suggestions.indexOf("getURL") + 1) * !!(article.indexOf("getURL") + 1);
    var observed = trace("REFERENCE history=" + past);
    return passed;
};


// EN: Verify reference metadata, display, clipboard, and query controls in a real code pane.
// RU: Проверить справочные данные, отображение, буфер и поиск в настоящем окне кода.
onTerminalEvent = function() {
    var delay = _root.referenceTestStock();
    var editor = desktopEditors[1];
    if (desktopReady * !!editor.frame * !referenceTestDone) {
        referenceTestDone = true;
        var format = _root.desktopCodeBuiltinEntry(editor.language, "TextFormat");
        var extent = _root.desktopCodeBuiltinEntry(editor.language, "TextFormat.getTextExtent");
        var mask = _root.desktopCodeBuiltinEntry(editor.language, "Button.setMask");
        var opened = _root.showDesktopCodeHelp(editor, format);
        var note = editor.helpNote;
        var shown = note.pane.details.text;
        var valid = !(format[6] - 1) * !(extent[6] - 1) * !(mask[6] - 2) *
            !!(shown.indexOf("Параметры") + 1) * !!note.pane.referenceFigure;
        var copied = _root.referenceTestCopy(note);
        var searched = _root.referenceTestSearch(note);
        var pause = thread.sleepMs(0);
        var previous = thread.sleepms(0);
        var cwd = styxRpc.pwd();
        var legacy = styxrpc.pwd();
        if (valid * copied * searched * !cwd.indexOf(legacy)) {
            var passed = trace("PASS reference article, copy, search, history and compatibility names");
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
    return delay;
};
