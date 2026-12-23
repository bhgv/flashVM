// Copyright (c) 2026 bhgv
// EN: Verify report recovery, copying, dismissal and a later independent task failure.
// RU: Проверить восстановление, копирование, закрытие отчёта и новый сбой задачи.

crashProbeStage = 0;
crashProbeNativeClipboard = false;
crashProbeSent = false;
crashProbeSource = false;
crashProbeNativeSource = false;
crashProbePage = false;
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
        if (note.pane.details.text == note.reportPages[0] && !desktopFront.welcome && !note.limboProbe) {
            note.limboProbe = _root.verifyCrashLimboClick(note);
        }
        if (note.limboProbe && note.pane.details.text == note.reportPages[0] && !desktopFront.welcome) {
            if (crashProbeNativeClipboard && !crashProbePage && note.reportPages.length > 1) {
                var stepped = _root.clickCrashProbeButton(note, 10);
                if (note.reportPage == 1) {
                    var returned = _root.clickCrashProbeButton(note, 9);
                    crashProbePage = note.reportPage == 0;
                    if (crashProbePage) {
                        trace("PASS both report page buttons preserve the full copied text");
                    }
                }
            }
            var copy = note.pane.getInstanceAtDepth(8);
            var position = [0];
            position.x = 7;
            position.y = 7;
            var global = copy.localToGlobal(position);
            if (crashProbeNativeClipboard) {
                if (!crashProbeSent) {
                    crashProbeSent = true;
                    trace("CRASH_CLICK " + Math.floor(position.x) + " " + Math.floor(position.y));
                }
            } else {
                var click = _root.pressDesktopFloatingNote(note, position.x, position.y, 2, 1);
            }
            if (!crashProbeSource) {
                crashProbeSource = _root.verifyCrashSourceClick(note);
            }
            if (crashProbeNativeClipboard && !crashProbeNativeSource) {
                crashProbeNativeSource = _root.verifyCrashNativeClick(note);
            }
            if (desktopEditorClipboard == note.text && crashProbeSource &&
                (!crashProbeNativeClipboard || (crashProbeNativeSource && crashProbePage))) {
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
        if (note.text.indexOf("diagnosticLeaf") < 0) {
            trace("PASS the running IDE opened a fresh asinc backtrace without old stacks");
            crashProbeStage = 2;
        }
    }
    if (timeLeft && crashProbeStage < 2) {
        var timer = setTimeout(_root.pollPairedCrashRecovery, 80);
    } else {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
// EN: Press a report toolbar button by its on-screen coordinates.
// RU: Нажать кнопку отчёта по её экранным координатам.
clickCrashProbeButton = function(note, depth) {
    var button = note.pane.getInstanceAtDepth(depth);
    var point = [0];
    point.x = 7;
    point.y = 7;
    var transformed = button.localToGlobal(point);
    return _root.pressDesktopFloatingNote(note, point.x, point.y, 2, 1);
};


// EN: Click the real Limbo frame and inspect the source from the mounted package.
// RU: Щёлкнуть реальный кадр Limbo и проверить исходник из смонтированного пакета.
verifyCrashLimboClick = function(note) {
    var row = 10;
    if (!note.limboGestureSent) {
        while (row < note.pane.details._height && !note.limboGestureSent) {
            var point = [0];
            point.x = note.pane.details._x + 35;
            point.y = note.pane.details._y + row;
            var transformed = note.pane.localToGlobal(point);
            var file = _root.desktopCrashFrameAt(note, point.x, point.y);
            if (file && file[0] == "limbo_fault.b" && file[1] == 5) {
                note.limboGestureSent = true;
                if (crashProbeNativeClipboard) {
                    trace("CRASH_CLICK " + Math.floor(point.x) + " " + Math.floor(point.y));
                } else {
                    var clicked = _root.pressDesktopFloatingNote(note, point.x, point.y, 2, 1);
                }
            }
            row = row + 4;
        }
    }
    var selected = desktopCrashSource && desktopCrashSource.title == "limbo_fault.b:5" &&
        desktopCrashSource.text.indexOf("▶ diagnosticLeaf() { raise") >= 0;
    if (selected) {
        trace("PASS a Limbo frame click opened and marked packaged source line 5");
    }
    return selected;
};


// EN: Select the first visible original source frame through the native text hit map.
// RU: Выбрать видимый исходный кадр через нативную карту попадания по тексту.
verifyCrashSourceClick = function(note) {
    var row = 10;
    var selected = false;
    while (row < note.pane.details._height && !selected) {
        var point = [0];
        point.x = note.pane.details._x + 35;
        point.y = note.pane.details._y + row;
        var transformed = note.pane.localToGlobal(point);
        var file = _root.desktopCrashFrameAt(note, point.x, point.y);
        if (file && file[0] == "as_fault.as" && file[1] == 2) {
            var clicked = _root.pressDesktopCrashFrame(note, point.x, point.y);
            selected = clicked && desktopCrashSource.title == "as_fault.as:2" &&
                desktopCrashSource.text.indexOf("▶     var failed = Async.post(7);") >= 0;
        }
        row = row + 4;
    }
    if (selected) {
        trace("PASS a frame click opened and marked source line 2");
    }
    return selected;
};
// EN: Select the reported native address and verify the actual C preview.
// RU: Выбрать нативный адрес отчёта и проверить открывшийся исходник C.
verifyCrashNativeClick = function(note) {
    var row = 10;
    var selected = false;
    while (row < note.pane.details._height && !selected) {
        var point = [0];
        point.x = note.pane.details._x + 35;
        point.y = note.pane.details._y + row;
        var transformed = note.pane.localToGlobal(point);
        var file = _root.desktopCrashFrameAt(note, point.x, point.y);
        if (file && !file[1]) {
            var clicked = _root.pressDesktopCrashFrame(note, point.x, point.y);
            selected = clicked && desktopCrashSource.title.indexOf("player_main.c:") >= 0 &&
                desktopCrashSource.text.indexOf("▶ ") >= 0;
        }
        row = row + 4;
    }
    if (selected) {
        trace("PASS a native frame click resolved the matching ELF and opened C source");
    }
    return selected;
};
crashProbeTimer = setTimeout(_root.pollPairedCrashRecovery, 80);
