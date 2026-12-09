// Copyright (c) 2026 bhgv
// EN: Verify report recovery, copying, dismissal and a later independent task failure.
// RU: Проверить восстановление, копирование, закрытие отчёта и новый сбой задачи.

crashProbeStage = 0;
crashProbeStart = getTimer();


// EN: Fail a detached script while the owner continues to run.
// RU: Вызвать сбой отдельной задачи при работающем основном потоке.
asinc function crashProbeWorker() {
    var failed = Async.post(7);
}


// EN: Exercise both floating note buttons, then wait for a new worker's report.
// RU: Проверить обе кнопки окна и дождаться отчёта новой рабочей задачи.
pollPairedCrashRecovery = function() {
    var note = desktopCrashReport;
    var timeLeft = getTimer() - crashProbeStart < 17000;
    if (crashProbeStage == 0 && note && !note.closed && note.text.indexOf("diagnosticLeaf") >= 0) {
        if (note.pane.details.text == note.text && !desktopFront.welcome) {
            var copy = note.pane.getInstanceAtDepth(8);
            var position = [0];
            position.x = 7;
            position.y = 7;
            var global = copy.localToGlobal(position);
            var click = _root.pressDesktopFloatingNote(note, position.x, position.y, 2, 1);
            if (desktopEditorClipboard == note.text) {
                trace("PASS previous backtrace opened and Copy copied every frame");
                var close = note.pane.getInstanceAtDepth(5);
                position.x = 7;
                position.y = 7;
                var global = close.localToGlobal(position);
                var click = _root.pressDesktopFloatingNote(note, position.x, position.y, 2, 1);
                if (note.closed && !hostInput.readCrashReport()) {
                    trace("PASS closing the report acknowledges it");
                    crashProbeStage = 1;
                    crashProbeTask = _root.crashProbeWorker();
                }
            }
        }
    }
    if (crashProbeStage == 1 && note && !note.closed && note.text.indexOf("crashProbeWorker") >= 0) {
        trace("PASS the running IDE opened a fresh asinc backtrace");
        crashProbeStage = 2;
    }
    if (timeLeft && crashProbeStage < 2) {
        var timer = setTimeout(_root.pollPairedCrashRecovery, 80);
    } else {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
crashProbeTimer = setTimeout(_root.pollPairedCrashRecovery, 80);
