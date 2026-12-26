// Copyright (c) 2026 bhgv
// EN: Exercise reference links, an independent draft and normal build/run/debug commands.
// RU: Проверить ссылки справки, независимый черновик и штатную сборку/запуск/отладку.
helpEditPhase = 0;
helpEditIndex = 0;
helpEditDebug = false;
helpEditNote = false;
helpEditDeadline = getTimer() + 60000;
helpEditIDs = ["edit5d0b2fffd63e04cfa64c0a466124", "editc439efdfd6e035e03033a6f0fb08",
    "editc48d01e887dd54ab187b02657001", "edita9d54acc87f10384a0e6a87ced7c"];
helpEditMarkers = ["HELP AS1 RUN", "HELP AS2 RUN", "HELP AS3 RUN", "HELP LIMBO RUN"];
helpEditSourceChecks = ["HELP AS1 RUN", "HELP AS2 RUN", "HELP AS3 RUN", "implement HelpLimbo;"];
helpEditResults = ["41", "42", "HELP AS3 RUN", "HELP LIMBO RUN"];
helpEditSlot = 0;

// EN/RU: Open source through the actual help router / открыть через штатный маршрутизатор.
helpEditOpen = function(editor) {
    var format = _root.desktopCodeBuiltinEntry(editor.language, "TextFormat");
    var opened = _root.showDesktopCodeHelp(editor, format);
    helpEditNote = editor.helpNote;
    helpEditIndex = editor.path.substr(7, 1) * 1;
    helpEditDebug = editor.path.indexOf("-debug") >= 0;
    var target = "examples/edit/en/" + helpEditIDs[helpEditIndex] + ".md";
    var followed = _root.followDesktopReference(helpEditNote, [0, 0,
        "global/en/ide-examples-help-workflow-README-md-74b2767e65c9ff62.md", false]);
    var state = helpEditNote.reference;
    if (state.history[state.index][1].indexOf(target) >= 0) {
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
        editor.frame[2].indexOf(helpEditSourceChecks[helpEditIndex]) >= 0) {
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
    if (helpEditPhase == 4 && !helpEditDebug && helpEditIndex == 3 &&
        view[1].indexOf(helpEditResults[3]) >= 0) {
        helpEditPhase = 5;
    }
};

// EN/RU: Observe Dis debug admission / наблюдать вход в отладчик Dis.
helpEditLocal = function() {
    if (helpEditDebug && helpEditIndex == 3 && helpEditPhase == 4 &&
        desktopWatch.ready && desktopDebugMenuAttached && desktopDisDraft &&
        desktopDisDraft[0] == "/HelpLimbo.b") {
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
