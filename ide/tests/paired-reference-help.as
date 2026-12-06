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


// EN: Check parameter descriptions and existing manual links outside the illustrated example.
// RU: Проверить параметры и ссылки прежнего справочника вне примера с иллюстрацией.
referenceTestCatalogue = function() {
    var method = _root.desktopCodeBuiltinEntry("as2", "Math.atan2");
    var math = _root.desktopCodeHelpPage("as2", method, 1);
    var builtin = _root.desktopCodeBuiltinEntry("limbo", "Sys.open");
    var limbo = _root.desktopCodeHelpPage("limbo", builtin, 1);
    return !!(math.indexOf("Вертикальная составляющая") + 1) * !!(math.indexOf("Math.atan2(1, -1)") + 1) *
        !!(limbo.indexOf("Режим открытия") + 1) * !!(limbo.indexOf("man/2/sys-open") + 1);
};


// EN: Check the worker reference, field names, separate locale keys and body search.
// RU: Проверить справку о потоках, имена полей, профили языков и поиск по тексту.
referenceTestExtensions = function() {
    var cancel = _root.desktopCodeBuiltinEntry("as2", "Async.cancel");
    var request = _root.desktopCodeHelpPage("as2", cancel, 0);
    var worker = _root.desktopCodeBuiltinEntry("as2", "AsyncTask.cancel");
    var stop = _root.desktopCodeHelpPage("as2", worker, 0);
    var as3 = _root.desktopCodeBuiltinEntry("as3", "trace");
    var debug = _root.desktopCodeHelpPage("as3", as3, 0);
    var limbo = _root.desktopCodeBuiltinEntry("limbo", "Math.atan2");
    var atan = _root.desktopCodeHelpPage("limbo", limbo, 0);
    var rows = _root.desktopReferenceMatches("as2", 0, "private input snapshot", 1);
    return !!(request.indexOf("id:Number") + 1) * !!(stop.indexOf("task.cancel()") + 1) *
        !!(debug.indexOf("trace(...arguments):void") + 1) * !!(atan.indexOf("Limbo") + 1) *
        !(atan.indexOf("Math.atan2(1, -1)") + 1) * !rows[0][0].indexOf("thread.runSuspended") *
        !(worker[6] - 2);
};


// EN: Run the documented mutex and channel calls with the View compiler's bytecode.
// RU: Выполнить описанные вызовы мьютекса и канала в байткоде компилятора View.
referenceTestSynchronization = function() {
    var guard = mutex.new();
    var locked = guard.set();
    var state = guard.state;
    var released = guard.reset();
    var closed = guard.close();
    var port = channel.create(1);
    var sent = port.send(42, channel.NOWAIT);
    var full = port.send(0, channel.NOWAIT);
    var message = port.recv(channel.NOWAIT);
    var retired = port.close();
    return locked * state * released * sent * !full * !(message - 42);
};


// EN: Follow a local type reference through the native shaped-text hit coordinates.
// RU: Перейти по ссылке на тип через нативные координаты разложенного текста.
referenceTestLink = function(note) {
    var pane = note.pane;
    var body = pane.details;
    var before = note.reference.history[0];
    var rows = before.pages[0].links;
    var link = false;
    var at = 0;
    while (!link * Math.max(0, rows.length - at)) {
        if (!rows[at][2].indexOf("TextField.setTextFormat.md")) {
            link = rows[at];
        }
        at = at + 1;
    }
    var found = false;
    if (link) {
        var left = body.getCaretX(link[0]);
        var localY = 3;
        while (!found * Math.max(0, body._height - localY - 2)) {
            var sample = [];
            sample.x = body._x + left + 6;
            sample.y = body._y + localY;
            var global = pane.localToGlobal(sample);
            var scalar = pane.getTextScalarAtPoint(3, sample.x, sample.y);
            if (!Math.max(0, link[0] - scalar) * Math.max(0, link[1] - scalar)) {
                var pressed = _root.pressDesktopReference(note, sample.x, sample.y);
                var title = pane.caption.text;
                found = pressed * !title.indexOf("TextField.setTextFormat");
            }
            localY = localY + 4;
        }
    }
    if (found) {
        var restored = _root.referenceTestPress(note, 1);
        found = restored * !note.reference.index;
    }
    return found;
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
        var source = note.reference.history[0][1].split("\n\n");
        var marker = trace("REFERENCE external=" + source[source.length - 1]);
        var valid = !(format[6] - 1) * !(extent[6] - 1) * !(mask[6] - 2) *
            !!(shown.indexOf("Параметры") + 1) * !!note.pane.referenceFigure;
        var copied = _root.referenceTestCopy(note);
        var linked = _root.referenceTestLink(note);
        var searched = _root.referenceTestSearch(note);
        var catalogued = _root.referenceTestCatalogue();
        var extensions = _root.referenceTestExtensions();
        var synchronized = _root.referenceTestSynchronization();
        var files = _root.referenceTestFiles();
        var collections = _root.referenceTestCollections();
        var movieClip = _root.referenceTestMovieClip(editor);
        var textField = _root.referenceTestTextField(editor);
        var bitmap = _root.referenceTestBitmapData(editor);
        var filters = _root.referenceTestRasterFilters(editor);
        var pause = thread.sleepMs(0);
        var previous = thread.sleepms(0);
        var cwd = styxRpc.pwd();
        var legacy = styxrpc.pwd();
        if (valid * copied * linked * searched * catalogued * extensions * synchronized * files *
            collections * movieClip * textField * bitmap * filters * !cwd.indexOf(legacy)) {
            var passed = trace("PASS reference article, copy, search, history and compatibility names");
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
    return delay;
};
