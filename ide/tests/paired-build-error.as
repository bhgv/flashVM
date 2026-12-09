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
        if (buildErrorObserved && desktopLocalActive == buildErrorSlot) {
            if (phase == 2) {
                originalErrorSlot = buildErrorSlot;
                buildErrorPhase = 3;
                var sent = _root.sendBuildErrorTestInput("fvd1:000000040000000000000077000000010000000000000000");
            }
            if (phase == 3 && buildErrorSlot == originalErrorSlot) {
                buildErrorPhase = 4;
                var closed = _root.sendBuildErrorTestInput("fvd1:000000010000000100010003000000000000000000000000");
            }
        }
    }
}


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
