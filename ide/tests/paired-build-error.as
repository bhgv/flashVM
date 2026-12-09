// Copyright (c) 2026 bhgv
// EN: Drive Build and F8 through the production paired desktop.
// RU: Проверить Build и F8 через штатную парную IDE.


// EN: Run one transition per committed stage and quit only after two valid reveals.
// RU: Сделать один переход на готовый снимок и выйти после двух успешных переходов к ошибке.
function onDesktopRecord() {
    var kind = desktopWire.substr(21, 8);
    if (!kind.indexOf("00010021")) {
        buildErrorObserved = false;
        if (!buildErrorPhase) {
            buildErrorPhase = 0;
        }
    }
    if (!kind.indexOf("00010030")) {
        var checked = _root.checkBuildErrorLocation();
    }
    if (!kind.indexOf("00010023")) {
        var phase = buildErrorPhase;
        if (!phase) {
            buildErrorPhase = 2;
            var queued = desktopChromeCommands.push([1, 3, ""]);
        }
    }
}


// EN: Verify the drawn overlay once the worker has centered the error, then retry via F8.
// RU: Проверить отрисованную подсказку после перехода к ошибке и повторить переход через F8.
verifyBuildErrorOverlay = function() {
    var pane = _root.desktopRootWindow(buildErrorSlot);
    var overlay = pane.compileError;
    var phase = buildErrorPhase;
    if (buildErrorObserved && desktopLocalActive == buildErrorSlot && overlay._desktopDiagnosticTip &&
        overlay.message.text == buildErrorNote && overlay._desktopDiagnosticRange &&
        pane._hitHeight - pane.body._y - pane.body._height <= 16) {
        if (phase == 2) {
            originalErrorSlot = buildErrorSlot;
            buildErrorPhase = 3;
            buildErrorObserved = false;
            var sent = _root.sendBuildErrorTestInput("fvd1:000000040000000000000077000000010000000000000000");
        }
        if (phase == 3 && buildErrorSlot == originalErrorSlot) {
            buildErrorPhase = 4;
            trace("PASS compiler range and arrow overlay preserved the source viewport");
            var closed = _root.sendBuildErrorTestInput("fvd1:000000010000000100010003000000000000000000000000");
        }
    }
    if (buildErrorPhase != 4) {
        if (getTimer() > 20000 && desktopReady && !desktopOpen) {
            trace("FAIL build overlay " + phase + " / " + buildErrorObserved + " / " + desktopLocalActive +
                " / " + buildErrorSlot + " / " + overlay.message.text);
            buildErrorPhase = 4;
            var quit = desktopChromeCommands.push([1, 7, ""]);
        } else {
            var retry = setTimeout(_root.verifyBuildErrorOverlay, 70);
        }
    }
};


// EN: Wait for the diagnostic view to finish before posting the next input.
// RU: Дождаться публикации диагностики, затем отправить следующий ввод.
sendBuildErrorTestInput = function(wire) {
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        desktopOutgoing = wire;
    } else {
        var retry = setTimeout(function() {
            var sent = _root.sendBuildErrorTestInput(wire);
        }, 50);
    }
};

var buildErrorTimer = setTimeout(_root.verifyBuildErrorOverlay, 70);
