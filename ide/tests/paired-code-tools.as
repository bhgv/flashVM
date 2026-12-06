// Copyright (c) 2026 bhgv
// EN: Exercise indexed source, completion, navigation and reference help on the live IDE.
// RU: Проверить индекс, подсказки, навигацию и справку в запущенной IDE.

codeTestBase = onTerminalEvent; // Real desktop event handler / штатная обработка событий.
codeTestStep = 0;              // Next UI step / следующий шаг интерфейса.
codeTestTurns = 0;             // Bound the observer's wait / ограничение ожидания проверки.
codeTestLibraryRow = 0 - 1;    // Selected standard-library row / строка стандартной библиотеки.


// EN: Return the row index of a named item, or -1. Tree rows wrap the tag.
// RU: Вернуть индекс названной записи либо -1. Строки дерева содержат вложенный тег.
codeTestFind = function(rows, name, tree) {
    var found = 0 - 1;
    var at = 0;
    while (!(found + 1) * Math.max(0, rows.length - at)) {
        var row = rows[at];
        if (tree) {
            row = row[0];
        }
        if (!(name.length - row[0].length) * !name.indexOf(row[0])) {
            found = at;
        }
        at = at + 1;
    }
    return found;
};


// EN: Deliver a hit at the actual displayed clip's local coordinates.
// RU: Передать попадание в координатах показанного MovieClip.
codeTestClick = function(editor, clip, route, button) {
    var point = [];
    point.x = 14;
    point.y = 7;
    var mapped = clip.localToGlobal(point);
    var handled = route(editor, 2, button, 2, point.x, point.y);
    return handled;
};


// EN: Write a compact pass or failure marker to the test's VFS workspace.
// RU: Записать краткий результат проверки в рабочую область VFS.
asinc function writeCodeTestResult(report) {
    var file = vfs.open("code-proof.txt", "wx");
    var bytes = [];
    var at = 0;
    while (Math.max(0, report.length - at)) {
        var added = bytes.push(report.charCodeAt(at));
        at = at + 1;
    }
    var written = file.write(bytes);
    var closed = file.close();
    return written;
}


// EN: Finish through the normal quit request after publishing the observed result.
// RU: Выйти штатной командой после записи наблюдённого результата.
finishCodeTest = function(report) {
    codeTestStep = 99;
    var task = _root.writeCodeTestResult(report);
    var done = task.onDone(function(reply) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    });
};


// EN: Check parser records, including a VFS include beside the source document.
// RU: Проверить записи парсера, включая включение VFS рядом с исходником.
testCodeIndex = function(editor) {
    var body = editor.pane.body;
    if (!!editor.frame[4].length * !!editor.codeIncludes.length * !!editor.codeRows.length *
        Math.max(0, body._x - 40)) {
        var owned = _root.codeTestFind(editor.codeTags, "codeTask", false);
        var imported = _root.codeTestFind(editor.codeIncludes[0][1], "support", false);
        if ((owned + 1) * (imported + 1)) {
            codeTestStep = 1;
            var caret = editor.frame[2].indexOf("sup;") + 3;
            var selected = _root.queueDesktopEditorJob(editor, ["select", caret, caret], false);
        }
    }
};


// EN: Request prefix completion and accept the included function or value.
// RU: Запросить подсказку по префиксу и принять функцию либо значение из включения.
testCodeCompletion = function(editor) {
    if (!(codeTestStep - 1)) {
        var prefix = _root.desktopCodePrefix(editor.frame);
        if (!(prefix[0].length - 3) * !prefix[0].indexOf("sup")) {
            codeTestStep = 2;
            var requested = _root.handleDesktopCodeCompletionKey(editor, 1, 32, 1, true);
        }
    } else {
        if (!!editor.codePopup * !!editor.pane.codeComplete) {
            var match = _root.codeTestFind(editor.codePopup.rows, "support", false);
            if ((match + 1) * Math.max(0, editor.codePopup.rows.length - editor.codePopup.page)) {
                var paged = _root.selectDesktopCodeChoice(editor, editor.codePopup.rows.length);
                if (editor.codePopup.top) {
                    codeTestStep = 3;
                    var accepted = _root.acceptDesktopCodeChoice(editor, match);
                }
            }
        }
    }
};


// EN: Open the library tab, select a row with a secondary click, and use Help.
// RU: Открыть вкладку библиотеки, выбрать строку правой кнопкой и открыть справку.
testCodeHelp = function(editor) {
    if (!(codeTestStep - 3) * !!(editor.frame[2].indexOf("return support;") + 1)) {
        var clicked = _root.codeTestClick(editor, editor.pane.codeShelf.tabs.getInstanceAtDepth(2),
            _root.routeDesktopCodeShelf, 1);
        var name = "Array";
        if (!editor.language.indexOf("limbo")) {
            name = "Sys";
        }
        var row = _root.codeTestFind(editor.codeRows, name, true);
        if (editor.codeTab * (row + 1)) {
            codeTestLibraryRow = row;
            codeTestStep = 4;
            editor.codeTop = row;
            var scrolled = _root.paintDesktopCodeShelf(editor);
            var selected = _root.codeTestClick(editor, editor.pane.codeShelf.rows.getInstanceAtDepth(row - editor.codeTop + 1),
                _root.routeDesktopCodeShelf, 4);
        }
    }
    if (!(codeTestStep - 4) * !!editor.codeHelp[1]) {
        var opened = _root.codeTestClick(editor, editor.pane.codeHelp.getInstanceAtDepth(1), _root.routeDesktopCodeHelp, 1);
        if (!!editor.helpNote.pane.details.text.length * !editor.codeHelp[1]) {
            var note = editor.helpNote;
            var sourceRect = [editor.pane._x, editor.pane._y, editor.pane._hitWidth];
            var wide = note.pane._hitWidth;
            var expanded = _root.toggleDesktopFloatingNote(note);
            var larger = Math.max(0, note.pane._hitWidth - wide);
            var normal = _root.toggleDesktopFloatingNote(note);
            var resized = _root.applyDesktopWindowSize(note.pane, [200, 80, 320, 220]);
            if (larger * !(note.pane._hitWidth - 320) * !(note.pane._hitHeight - 220) *
                !(note.pane._x - 200) * !(note.pane._y - 80) * !(editor.pane._x - sourceRect[0]) *
                !(editor.pane._y - sourceRect[1]) * !(editor.pane._hitWidth - sourceRect[2])) {
                var closed = _root.closeDesktopFloatingNote(note);
                codeTestStep = 5;
                var armed = _root.testCodeLibraryHold(editor);
            } else {
                var failed = _root.finishCodeTest("FAIL independent help window geometry");
            }
        }
    }
};


// EN: Run the observer between ordinary desktop turns, yielding for native workers.
// RU: Выполнять проверку между штатными проходами, уступая нативным потокам.
onTerminalEvent = function() {
    var delay = _root.codeTestBase();
    var editor = desktopEditors[1];
    if (!!editor.frame * desktopReady * !desktopOutgoing * !editor.pending) {
        var step = codeTestStep;
        if (!step) {
            var checked = _root.testCodeIndex(editor);
        }
        if (!(step - 1) + !(step - 2)) {
            var checked = _root.testCodeCompletion(editor);
        }
        if (!(step - 3) + !(step - 4)) {
            var checked = _root.testCodeHelp(editor);
        }
        if (!(step - 5) + !(step - 6)) {
            var checked = _root.testCodeLibraryInsert(editor);
        }
        if (!(step - 7) * !(editor.synced - editor.frame[6])) {
            var completed = _root.finishCodeTest("PASS " + editor.language);
        }
    }
    if (Math.max(0, 98 - codeTestStep)) {
        codeTestTurns = codeTestTurns + 1;
        delay = 15;
        if (Math.max(0, codeTestTurns - 500)) {
            var failed = _root.finishCodeTest("FAIL step=" + codeTestStep + " tags=" + editor.codeTags.length +
                " includes=" + editor.codeIncludes.length + " popup=" + !!editor.codePopup);
        }
    }
    return delay;
};
