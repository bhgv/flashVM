// Copyright (c) 2026 bhgv
// EN: Test and then debug a print-only Limbo draft through the right shelf.
// RU: Выполнить Test и Debug для короткого черновика Limbo с правой полки.

shortPhase = 0; // Current observer action / Текущее действие наблюдателя.
shortDeadline = getTimer() + 23000; // Deadline for the desktop / Срок ожидания IDE.
shortSource = "include \"sys.m\";\n\ns := load Sys Sys->PATH;\n\ns->print(\"jkl\\n\");\n"; // Unsaved buffer / Черновик.
shortEditor = false; // Editor to refocus after Test / Редактор для возврата после Test.
shortTestSlot = 0; // Test console slot / Позиция консоли Test.
shortDebugConsole = false; // Docked Debug console / Свёрнутая консоль Debug.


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
        var opened = _root.submitDesktopChrome(4, [8, 0, 0, 5]);
        if (desktopMenuOpen == 5 && desktopMenuRows[5].length == 3 && !desktopDebugRemote) {
            shortPhase = 5;
            var debugged = _root.submitDesktopChrome(4, [8, 0, 0, 72]);
        }
    }
    if (shortPhase == 54 && desktopDebugMenuAttached && watch.ready && watch.line == 3 &&
        tab.frame && tab.path == desktopDisDraft[0]) {
        shortPhase = 6;
        var step = _root.shortPressRemote(43);
    }
    var scroll = _root.shortScroll(watch);
    if (shortPhase == 60 && desktopLocalScroll == shortInitialScroll + 40 && watch.line == 5) {
        shortPhase = 61;
        trace("PASS desktop scroll preserves the stopped Limbo task");
        shortRetiredTask = desktopDebugTask;
        var opened = _root.submitDesktopChrome(4, [8, 0, 0, 5]);
        var restarted = _root.submitDesktopChrome(4, [8, 0, 0, 74]);
    }
    if (shortPhase == 61 && watch.ready && watch.line == 3 && desktopDebugTask != shortRetiredTask) {
        shortPhase = 62;
        shortRetiredTask = desktopDebugTask;
        var opened = _root.submitDesktopChrome(4, [8, 0, 0, 5]);
        var stopped = _root.submitDesktopChrome(4, [8, 0, 0, 73]);
    }
    if (shortPhase == 62 && !watch.ready) {
        shortPhase = 63;
        var focused = _root.focusDesktopCodePane(shortEditor);
    }
    if (shortPhase == 63 && editor == shortEditor && !editor.pending) {
        shortPhase = 64;
        var opened = _root.submitDesktopChrome(4, [8, 0, 0, 5]);
        var started = _root.submitDesktopChrome(4, [8, 0, 0, 72]);
    }
    if (shortPhase == 64 && watch.ready && watch.line == 3 && desktopDebugTask != shortRetiredTask) {
        shortDebugConsole = false;
        if (_root.shortFindDockedConsole()) {
            shortPhase = 8;
            var resumed = _root.shortPressRemote(41);
        }
    }
};


// EN: Scroll the paused task's desktop. The SDL fixture also overscrolls and reverses in the empty area.
// RU: Прокрутить стол при остановленной задаче. Тест SDL также прокручивает пустую область за край и обратно.
shortScroll = function(watch) {
    if (shortNativeWheel && shortPhase == 60 && getTimer() > shortDeadline) {
        trace("FAIL wheel position " + desktopLocalScroll + " expected " + (shortInitialScroll + 40));
    }
    if (shortPhase == 6 && watch.ready && watch.line == 5) {
        shortPhase = 60;
        shortInitialScroll = desktopLocalScroll;
        if (shortNativeWheel) {
            var dismissed = _root.dismissDesktopWelcome();
            var scrolled = _root.submitDesktopWheel(2, desktopChromeWorkers[2].bounds[2]);
            shortPhase = 65;
        } else {
            var scrolled = _root.submitDesktopWheel(2, 40);
        }
    }
    if (shortPhase == 65 && desktopLocalScroll == desktopChromeWorkers[2].bounds[2] &&
        !desktopCameraPending && !desktopViewportPending && !desktopViewportFlight) {
        shortPhase = 60;
        shortInitialScroll = desktopLocalScroll - 80;
        trace("DESKTOP_WHEEL 85 120 1");
    }
};


// EN: Press the displayed remote button at depth using the real note hit path.
// RU: Нажать видимую кнопку пульта по её глубине через штатный поиск цели.
shortPressRemote = function(depth) {
    var note = desktopDebugRemote;
    var button = note.pane.getInstanceAtDepth(depth);
    var point = [];
    point.x = 5;
    point.y = 5;
    var mapped = button.localToGlobal(point);
    var pressed = _root.pressDesktopFloatingNote(note, point.x, point.y, 2, 1);
};


// EN: Open the bundled interface, handle a missing source and return to the same paused draft.
// RU: Открыть интерфейс из SDK, обработать недоступный исходник и вернуться в остановленный черновик.
shortVisitSources = function(group, draft) {
    var sdk = group.names["source:/include/limbo/sys.m"];
    if (shortPhase == 5 && sdk && draft.frame && draft.path == desktopDisDraft[0] &&
        _root.shortFindDockedConsole()) {
        shortPhase = 51;
        var opened = _root.pressDesktopDebugTab(draft, 5 + sdk[0] - group.first);
    }
    if (shortPhase == 51 && draft.tab == sdk && draft.frame && draft.debugText.indexOf("Sys: module") >= 0) {
        shortPhase = 52;
        var missing = _root.desktopDebugTab(group, 0, "/missing-debug-header.m", "limbo");
        var opened = _root.visitDesktopDebugTab(group, missing, 0, 0, true);
    }
    if (shortPhase == 52 && draft.path == "/missing-debug-header.m" && draft.message == "Source unavailable") {
        shortPhase = 54;
        var source = group.names["source:" + desktopDisDraft[0]];
        var opened = _root.pressDesktopDebugTab(draft, 5 + source[0] - group.first);
    }
};


// EN: Require a separate console owner but only a shelf card while execution is stopped.
// RU: Проверить, что до вывода консоль представлена только карточкой на полке.
shortFindDockedConsole = function() {
    var slot = 1;
    while (slot < 9 && !shortDebugConsole) {
        var terminal = desktopTerminals[slot];
        if (slot != shortTestSlot && terminal.pane && !terminal.pane._visible) {
            shortDebugConsole = terminal;
        }
        slot = slot + 1;
    }
    return !!shortDebugConsole;
};


// EN: Poll the desktop and require both output and retirement of the selected task.
// RU: Дождаться и вывода, и завершения выбранной задачи.
pollShortDebug = function() {
    var editor = desktopEditors[desktopEditorActive];
    var watch = desktopWatch;
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        var started = _root.shortStart(editor);
        var debugged = _root.shortDebug(editor, watch, watch.sourceGroup.active);
        var visited = _root.shortVisitSources(watch.sourceGroup, watch.sourceGroup.active);
        var retired = desktopDebugTaskRows[0];
        var complete = shortPhase == 9 && shortDebugConsole.pane._visible &&
            retired[0] == desktopDebugTask && retired[1] == "g" && !watch.ready;
        if (complete || getTimer() > shortDeadline) {
            if (complete) {
                trace("PASS paired Limbo Test then Debug stopped and stepped through the print-only draft");
            } else {
                var draft = watch.sourceGroup.active;
                trace("FAIL short Limbo Debug phase " + shortPhase + " / " + watch.line + " / " + draft.path +
                    " / " + draft.message + " / " + desktopDisDraft[0]);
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
