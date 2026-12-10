// Copyright (c) 2026 bhgv
// EN: Test and then debug a print-only Limbo draft through the right shelf.
// RU: Выполнить Test и Debug для короткого черновика Limbo с правой полки.

shortPhase = 0; // Current observer action / Текущее действие наблюдателя.
shortDeadline = getTimer() + 23000; // Deadline for the desktop / Срок ожидания IDE.
shortSource = "include \"sys.m\";\n\ns := load Sys Sys->PATH;\n\ns->print(\"jkl\\n\");\n"; // Unsaved buffer / Черновик.
shortEditor = false; // Editor to refocus after Test / Редактор для возврата после Test.
shortTestSlot = 0; // Test console slot / Позиция консоли Test.


// EN: Enter the unsaved example and run Test in the selected editor.
// RU: Ввести пример в черновик и вызвать Test в выбранном редакторе.
shortStart = function(editor) {
    if (shortPhase == 0) {
        shortPhase = 1;
        var created = desktopChromeCommands.push([1, 28, ""]);
    }
    if (shortPhase == 1 && editor.frame && editor.language == "limbo" && !editor.path) {
        shortPhase = 2;
        var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, shortSource], false);
    }
    if (shortPhase == 2 && editor.frame[2] == shortSource && !editor.pending) {
        shortEditor = editor;
        shortPhase = 3;
        var tested = desktopChromeCommands.push([1, 62, ""]);
    }
};

var shortShellReply = _root.applyDesktopShellReply; // Original console handler / Штатный обработчик консоли.


// EN: Require stdout from each run's own console, after Continue for Debug.
// RU: Проверить stdout в консоли каждого запуска, для Debug после Continue.
applyDesktopShellReply = function(terminal, view) {
    var rendered = _root.shortShellReply(terminal, view);
    if (shortPhase == 8 && terminal.slot != shortTestSlot && view[1].indexOf("jkl") >= 0) {
        shortPhase = 9;
    }
    if (shortPhase == 3 && view[1].indexOf("jkl") >= 0) {
        shortTestSlot = terminal.slot;
        shortPhase = 4;
    }
};


// EN: Refocus the editor, then step from the load statement to print in its source tab.
// RU: Вернуть фокус редактору, затем шагнуть от load к print в его вкладке исходника.
shortDebug = function(editor, watch, tab) {
    if (shortPhase == 4) {
        shortPhase = 41;
        var focused = _root.focusDesktopCodePane(shortEditor);
    }
    if (shortPhase == 41 && editor == shortEditor && !editor.pending) {
        shortPhase = 5;
        var debugged = desktopChromeCommands.push([1, 64, ""]);
    }
    if (shortPhase == 5 && desktopDebugMenuAttached && watch.ready && watch.line == 3 &&
        tab.frame && tab.path == desktopDisDraft[0]) {
        shortPhase = 6;
        var step = desktopChromeCommands.push([1, 42, ""]);
    }
    if (shortPhase == 6 && watch.ready && watch.line == 5) {
        shortPhase = 8;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
};


// EN: Poll the desktop and require both output and retirement of the selected task.
// RU: Дождаться и вывода, и завершения выбранной задачи.
pollShortDebug = function() {
    var editor = desktopEditors[desktopEditorActive];
    var watch = desktopWatch;
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        var started = _root.shortStart(editor);
        var debugged = _root.shortDebug(editor, watch, watch.sourceGroup.active);
        var retired = desktopDebugTaskRows[0];
        var complete = shortPhase == 9 && retired[0] == desktopDebugTask && retired[1] == "g" && !watch.ready;
        if (complete || getTimer() > shortDeadline) {
            if (complete) {
                trace("PASS paired Limbo Test then Debug stopped and stepped through the print-only draft");
            } else {
                trace("FAIL short Limbo Debug phase " + shortPhase + " / " + watch.line + " / " + desktopDebugTask +
                    " / " + watch.stateNote + " / " + desktopDisDraft[0]);
            }
            shortPhase = 10;
            var quit = desktopChromeCommands.push([1, 7, ""]);
        }
    }
    if (shortPhase != 10) {
        var timer = setTimeout(_root.pollShortDebug, 60);
    }
};

var shortTimer = setTimeout(_root.pollShortDebug, 60); // First desktop poll / Первый опрос IDE.
