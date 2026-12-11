// Copyright (c) 2026 bhgv
// EN: Reject a Limbo build before opening any debugger window.
// RU: Отклонить сборку Limbo до открытия окон отладчика.

invalidPhase = 0; // Observer phase / Этап проверки.
invalidSource = "include \"sys.h\";\n"; // Missing header / Отсутствующий заголовок.
invalidDeadline = getTimer() + 15000; // Fixture deadline / Срок ожидания.


// EN: Observe a compile diagnostic if it is published in the build console.
// RU: Принять диагностику, если она опубликована в консоли сборки.
function onDesktopRecord() {
    if (invalidPhase == 4 && desktopWire.substr(21, 8) == "00010022" &&
        desktopWire.substr(37, 16) == "0000000200000000" &&
        desktopWire.substr(125).indexOf("sys.h") >= 0) {
        invalidDiagnostic = true;
    }
}


// EN: Wait for the editable draft, check its first painted colors, then start Debug.
// RU: Дождаться черновика, проверить первый показ цветов и вызвать Debug.
pollInvalidDebug = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        if (invalidPhase == 0) {
            invalidPhase = 1;
            var dismissed = _root.dismissDesktopWelcome();
            var opened = _root.dispatchDesktopChromeCommand(1, 28);
        }
        if (invalidPhase == 1 && editor.frame && editor.language == "limbo") {
            invalidPhase = 2;
            invalidEditor = editor;
            var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, invalidSource], false);
        }
        if (invalidPhase == 2 && editor.frame[2] == invalidSource) {
            invalidPhase = 21;
            var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, " "], false);
        }
        if (invalidPhase == 21 && editor.frame[2] == invalidSource + " ") {
            invalidInk = !!editor.frame.editDelta && editor.pane.body.text == editor.frame[2] &&
                editor.pane.body.colorRuns[0].indexOf("1111111") == 0;
            invalidPhase = 3;
            var menu = _root.submitDesktopChrome(4, [8, 0, 0, 5]);
        }
        if (invalidPhase == 3 && desktopMenuOpen == 5 && !desktopDebugRemote) {
            invalidPhase = 4;
            var started = _root.submitDesktopChrome(4, [8, 0, 0, 72]);
        }
        var diagnosed = invalidPhase == 4 && (invalidEditor.frame[9] || invalidDiagnostic);
        if (diagnosed || getTimer() > invalidDeadline) {
            var finished = _root.finishInvalidDebug(diagnosed);
        }
    }
    if (invalidPhase != 5) {
        var next = setTimeout(_root.pollInvalidDebug, 40);
    }
};

// EN: Report the result and acknowledge shutdown in the test session.
// RU: Сообщить результат и подтвердить завершение тестового сеанса.
finishInvalidDebug = function(diagnosed) {
    var opened = desktopDebugRemote || desktopWatch || desktopDisDraft;
    if (diagnosed && invalidInk && !opened) {
        trace("PASS rejected Limbo Debug keeps highlighting and opens no debug tools");
    } else {
        trace("FAIL rejected Limbo Debug phase " + invalidPhase + " diagnostic " + diagnosed +
            " colors " + invalidInk + " debugger " + !!opened);
    }
    invalidPhase = 5;
    var closed = desktopChromeCommands.push([1, 7, ""]);
};

var invalidTimer = setTimeout(_root.pollInvalidDebug, 40); // First poll / Первый опрос.
