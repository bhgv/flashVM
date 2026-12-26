// Copyright (c) 2026 bhgv
// EN: Exercise reference links, an independent draft and normal build/run/debug commands.
// RU: Проверить ссылки справки, независимый черновик и штатную сборку/запуск/отладку.
helpEditPhase = 0;
helpEditIndex = 0;
helpEditDebug = false;
helpEditNote = false;
helpEditDeadline = getTimer() + 60000;
// EN/RU: Replaced with the installed executable catalog by the native test.
helpEditIDs = [];
helpEditMarkers = [];
helpEditSourceChecks = [];
helpEditResults = [];
helpEditLanguages = [];
helpEditProject = [];
helpEditSlot = 0;

// EN/RU: Open source through the actual help router / открыть через штатный маршрутизатор.
helpEditOpen = function(editor) {
    var format = _root.desktopCodeBuiltinEntry(editor.language, "TextFormat");
    var opened = _root.showDesktopCodeHelp(editor, format);
    helpEditNote = editor.helpNote;
    helpEditIndex = editor.path.substr(7, 2) * 1;
    helpEditDebug = editor.path.indexOf("-debug") >= 0;
    var target = "examples/edit/en/" + helpEditIDs[helpEditIndex] + ".md";
    var state = helpEditNote.reference;
    if (state) {
        var preview = _root.followDesktopReference(helpEditNote, [0, 0, target, false]);
        var address = "open-example/" + helpEditIDs[helpEditIndex];
        if (state.history[state.index][1].indexOf(address) >= 0) {
            helpEditSlot = desktopEditorActive;
            helpEditPhase = 2;
            var action = _root.followDesktopReference(helpEditNote, [0, 0, address, false]);
        }
    }
};

// EN/RU: Compile the selected source and launch through ordinary commands / собрать и запустить.
helpEditDrive = function(editor) {
    if (helpEditPhase == 0) {
        helpEditPhase = 1;
        var opened = _root.helpEditOpen(editor);
    }
    if (helpEditPhase == 2 && desktopEditorActive != helpEditSlot &&
        editor.frame[2].indexOf(helpEditSourceChecks[helpEditIndex]) >= 0 &&
        (!helpEditProject[helpEditIndex] || editor.path.indexOf("/HelpExample-") == 0)) {
        trace("PASS help editor " + helpEditMarkers[helpEditIndex]);
        helpEditPhase = 3;
        var build = desktopChromeCommands.push([1, 63, ""]);
    }
    if (helpEditPhase == 3 && _root.desktopRootWindow(2).body.text.indexOf("Build status=0 stage=0") >= 0) {
        trace("PASS help compile " + helpEditMarkers[helpEditIndex]);
        helpEditPhase = 4;
        var launch = desktopChromeCommands.push([1, [62, 64][1 * helpEditDebug], ""]);
    }
};

// EN/RU: Capture ordinary trace output / наблюдать штатный вывод trace.
helpEditStockOutput = _root.updateDesktopSVGTestOutput;
updateDesktopSVGTestOutput = function(editor, text) {
    var rendered = _root.helpEditStockOutput(editor, text);
    if (helpEditPhase == 4 && !helpEditDebug && editor.movieStandalone &&
        text.indexOf(helpEditResults[helpEditIndex]) >= 0) {
        helpEditPhase = 5;
    }
};

// EN/RU: Observe actual SWF source stop / наблюдать реальную остановку SWF на исходнике.
helpEditStockDebug = _root.advanceDesktopSVGDebug;
advanceDesktopSVGDebug = function(editor) {
    var advanced = _root.helpEditStockDebug(editor);
    var guest = editor.sceneMovie;
    if (helpEditPhase == 4 && helpEditDebug && editor.movieStandalone && guest.debugStop && guest.debugLine > 0) {
        helpEditPhase = 5;
    }
};

// EN/RU: Observe the Limbo program's terminal output / наблюдать вывод Limbo.
helpEditStockShell = _root.applyDesktopShellReply;
applyDesktopShellReply = function(terminal, view) {
    var rendered = _root.helpEditStockShell(terminal, view);
    if (helpEditPhase == 4 && !helpEditDebug && helpEditLanguages[helpEditIndex] == "limbo" &&
        view[1].indexOf(helpEditResults[helpEditIndex]) >= 0) {
        helpEditPhase = 5;
    }
};

// EN/RU: Observe Dis debug admission / наблюдать вход в отладчик Dis.
helpEditLocal = function() {
    if (helpEditDebug && helpEditLanguages[helpEditIndex] == "limbo" && helpEditPhase == 4 &&
        desktopWatch.ready && desktopDebugMenuAttached && desktopDisDraft &&
        desktopDisDraft[0].indexOf(helpEditMarkers[helpEditIndex]) >= 0) {
        helpEditPhase = 5;
    }
};

// EN/RU: Report editor identities when admission fails / сообщить состояние редакторов при ошибке.
helpEditReport = function() {
    trace("active " + desktopEditorActive + " old " + helpEditSlot);
    var slot = 1;
    while (slot <= 8) {
        var item = desktopEditors[slot];
        if (item) {
            trace("slot " + slot + " language " + item.language + " focused " + item.focused);
            if (item.frame) {
                trace(item.frame[2].substr(0, 500));
            }
        }
        slot++;
    }
};

// EN/RU: Wait for the acknowledged editor and debugger state / дождаться подтверждений.
helpEditPoll = function() {
    var editor = desktopEditors[desktopEditorActive];
    var idle = desktopReady && !desktopOpen && !desktopOutgoing && !desktopEditorBarrier;
    if (idle && editor.frame) {
        var driven = _root.helpEditDrive(editor);
    }
    var local = _root.helpEditLocal();
    if (idle && (helpEditPhase == 5 || getTimer() > helpEditDeadline)) {
        if (helpEditPhase == 5) {
            trace("PASS help " + ["run ", "debug "][1 * helpEditDebug] + helpEditMarkers[helpEditIndex]);
        } else {
            trace("FAIL help example phase " + helpEditPhase + " index " + helpEditIndex);
            trace(_root.desktopRootWindow(2).body.text);
            var reported = _root.helpEditReport();
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000010000000000000000";
    } else {
        var next = setTimeout(_root.helpEditPoll, 80);
    }
};
helpEditTimer = setTimeout(_root.helpEditPoll, 80);
