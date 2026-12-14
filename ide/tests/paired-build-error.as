// Copyright (c) 2026 bhgv
// EN: Drive Build and F8 through the production paired desktop.
// RU: Проверить Build и F8 через штатную парную IDE.


// EN: Run one transition per committed stage and build after the source pane is shown.
// RU: Сделать один переход на готовый снимок и запустить сборку после показа исходника.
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


// EN: Move the mouse into the balloon and check the new rectangle and the source mark.
// RU: Навести мышь на балун и проверить новое положение и отметку исходника.
checkBuildErrorMouse = function(pane, overlay) {
    var before = overlay._desktopDiagnosticTip;
    var point = [];
    var x = before[0] + before[2] / 2;
    var y = before[1] + before[3] / 2;
    point.x = x;
    point.y = y;
    var converted = pane.localToGlobal(point);
    var moved = _root.hoverDesktopEditorDiagnostic(pane._desktopEditor, point.x, point.y);
    var after = overlay._desktopDiagnosticTip;
    var caret = pane._desktopEditor.diagnosticCaret;
    var clear = after && (x < after[0] || x > after[0] + after[2] || y < after[1] || y > after[1] + after[3]);
    var caretClear = after && (!caret || after[1] >= caret[1] || after[1] + after[3] <= caret[0]);
    var anchorInside = after && after[4] >= after[0] + 11 && after[4] <= after[0] + after[2] - 11;
    buildErrorPlacement = before + " -> " + after + " / caret " + caret;
    buildErrorPlacement = buildErrorPlacement + " / " + clear + " / " + caretClear + " / " + anchorInside;
    var away = _root.hoverDesktopEditorDiagnostic(false, 0 - 20, 0 - 20);
    return clear && caretClear && anchorInside && pane.compileError == overlay && overlay._desktopDiagnosticRange;
};


// EN: Observe a built diagnostic, dismiss it with Escape, revisit with F8,
// then make sure the first typed character hides the revisited balloon.
// RU: Проверить диагноз сборки, скрыть по Escape, вернуть по F8 и убедиться,
// что первый введённый символ прячет балун.
verifyBuildErrorOverlay = function() {
    var pane = _root.desktopRootWindow(buildErrorSlot);
    var overlay = pane.compileError;
    var phase = buildErrorPhase;
    if (buildErrorObserved && desktopLocalActive == buildErrorSlot && overlay._desktopDiagnosticTip &&
        overlay.balloon.message.text == buildErrorNote && overlay._desktopDiagnosticRange &&
        pane._hitHeight - pane.body._y - pane.body._height <= 16) {
        if (phase == 2 && _root.checkBuildErrorMouse(pane, overlay)) {
            originalErrorSlot = buildErrorSlot;
            var escaped = _root.dispatchDesktopFocusedKey(1, 27, 1, "", false);
            if (escaped && !overlay._desktopDiagnosticTip && overlay._desktopDiagnosticRange) {
                buildErrorPhase = 3;
                buildErrorObserved = false;
                var key = _root.dispatchDesktopFocusedKey(1, 119, 1, "", false);
                if (!key) {
                    var sent = _root.sendBuildErrorTestInput("fvd1:000000040000000000000077000000010000000000000000");
                }
            }
        }
        if (phase == 3 && buildErrorSlot == originalErrorSlot) {
            var typed = _root.dispatchDesktopFocusedKey(4, 0, 0, "x", false);
            if (typed && !overlay._desktopDiagnosticTip) {
                buildErrorPhase = 4;
                var closed = _root.sendBuildErrorTestInput("fvd1:000000010000000100010003000000000000000000000000");
            }
        }
    }
    var fixed = desktopFront.getInstanceAtDepth(desktopDialogLayerDepth);
    var dialog = fixed.item57 || fixed.item151 || _root.desktopLayer(desktopFront, 5).item55;
    if (phase == 4 && desktopReady && !desktopOpen && !desktopEditorBarrier && dialog) {
        // EN: The typing check left an unsaved revision. Confirm discard in the ordinary modal.
        // RU: После проверки ввода осталась несохранённая правка. Подтвердить сброс в штатном диалоге.
        buildErrorPhase = 5;
        trace("PASS diagnostic balloon moved, dismissed, and left the source viewport intact");
        var quit = desktopChromeCommands.push([1, 7, ""]);
    }
    if (buildErrorPhase != 5) {
        if (getTimer() > 20000 && desktopReady && !desktopOpen) {
            trace("FAIL build overlay " + phase + " / " + buildErrorObserved + " / " + desktopLocalActive +
                " / " + buildErrorSlot + " / " + overlay.balloon.message.text);
            trace("Diagnostic geometry " + overlay._desktopDiagnosticTip + " / " + buildErrorPlacement);
            trace("Diagnostic serial " + pane._desktopCompileMark[5] + " / " + pane._desktopEditor.dismissedCompileSerial);
            trace("Diagnostic range " + pane._desktopEditor.frame[9] + " / " + overlay._desktopDiagnosticRange);
            buildErrorPhase = 5;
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
