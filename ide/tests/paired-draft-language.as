// Copyright (c) 2026 bhgv
// EN: Recover the screenshot's Limbo buffer from an unsaved AS2 editor.
// RU: Переключить Limbo-буфер из примера на фото в неназванном редакторе AS2.

draftLanguagePhase = 0; // Current observer action.
draftLanguageSlot = 0; // Editor slot throughout the change.
draftLanguageWorker = false; // Same editor owner and undo history.
draftLanguageText = "include \"sys.m\";\n\nsys := load Sys Sys->PATH;\n\nsys->print(\"limbo draft ran\\n\");\n";
draftLanguageDeadline = getTimer() + 18000; // Bound the screenshot regression.


// EN: Observe the build diagnostic on the same display path as the user.
// RU: Получить сообщение сборки по тому же каналу, что и пользователь.
function onDesktopRecord() {
    if (draftLanguagePhase == 3 && desktopWire.substr(21, 8) == "00010030" &&
        desktopWire.indexOf("This source begins with a Limbo include") >= 0) {
        draftLanguagePhase = 31;
    }
}


// EN: Confirm the same buffer can run through the Limbo compiler and the IDE console.
// RU: Подтвердить запуск того же буфера через компилятор Limbo и консоль IDE.
draftLanguageShellReply = _root.applyDesktopShellReply;
applyDesktopShellReply = function(terminal, view) {
    var rendered = _root.draftLanguageShellReply(terminal, view);
    if (draftLanguagePhase == 5 && view[1].indexOf("limbo draft ran") >= 0) {
        trace("PASS paired AS2 draft switched to Limbo and ran without saving");
        draftLanguagePhase = 6;
    }
};


// EN: Open the wrong draft type, insert the Limbo example and drive the normal shelf actions.
// RU: Открыть черновик AS2, вставить пример Limbo и вызвать штатные команды полки.
drivePairedDraftLanguage = function(editor) {
    if (draftLanguagePhase == 0 && desktopReady && !desktopOpen) {
        draftLanguagePhase = 1;
        var created = desktopChromeCommands.push([1, 30, ""]);
    }
    if (draftLanguagePhase == 1 && editor.frame && editor.language == "as2" && !editor.path) {
        draftLanguageSlot = editor.slot;
        draftLanguageWorker = editor.task;
        draftLanguagePhase = 2;
        var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, draftLanguageText], false);
    }
    if (draftLanguagePhase == 2 && editor.frame[2] == draftLanguageText && !editor.pending) {
        draftLanguagePhase = 3;
        var compiled = desktopChromeCommands.push([1, 63, ""]);
    }
    if (draftLanguagePhase == 31 && editor.pane.compileError._desktopDiagnosticTip &&
        editor.pane.compileError._desktopDiagnosticRange[0] == 8) {
        draftLanguagePhase = 4;
        var switched = desktopChromeCommands.push([1, 66, ""]);
    }
    if (draftLanguagePhase == 4 && editor.language == "limbo" && editor.slot == draftLanguageSlot &&
        editor.task == draftLanguageWorker && !editor.path && editor.frame[2] == draftLanguageText) {
        draftLanguagePhase = 5;
        var tested = desktopChromeCommands.push([1, 62, ""]);
    }
};


// EN: Yield between separate owner replies and stop through the workspace Quit command.
// RU: Между ответами владельцев уступать управление и завершать через команду Quit.
pollPairedDraftLanguage = function() {
    var editor = desktopEditors[desktopEditorActive];
    var driven = _root.drivePairedDraftLanguage(editor);
    if ((draftLanguagePhase == 6 || getTimer() > draftLanguageDeadline) && !desktopOpen && !desktopOutgoing) {
        if (draftLanguagePhase != 6) {
            trace("FAIL draft language phase " + draftLanguagePhase + " / " + editor.language +
                " / " + _root.desktopRootWindow(2).body.text);
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        var timer = setTimeout(_root.pollPairedDraftLanguage, 60);
    }
};

draftLanguageTimer = setTimeout(_root.pollPairedDraftLanguage, 60); // First observation.
