// Copyright (c) 2026 bhgv
// EN: Run a source command through the actual Inferno terminal and wait for its error.
// RU: Запустить исходник из настоящего терминала Inferno и дождаться его ошибки.


// EN: Advance the observer as complete views and diagnostic records arrive.
// RU: Продвигать проверку по завершённым снимкам и сообщениям диагностики.
function onDesktopRecord() {
    var kind = desktopWire.substr(21, 8);
    if (!kind.indexOf("00010021")) {
        scriptMarked = false;
        if (!scriptPhase) {
            scriptPhase = 0;
        }
    }
    if (!kind.indexOf("00010030")) {
        var checked = _root.checkScriptDiagnostic();
    }
    if (!kind.indexOf("00010022")) {
        var text = desktopWire.substr(125);
        if (!text.indexOf("Terminal\n")) {
            scriptTerminal = text;
        }
        if (!text.indexOf("/syntax-example.b\n")) {
            scriptSyntax = true;
        }
    }
    if (!kind.indexOf("00010023")) {
        var phase = scriptPhase;
        var pointer = "fvd1:000000010000000100010024" + desktopFrontTicket;
        if (!phase) {
            scriptPhase = 1;
            desktopOutgoing = pointer + "000003a4000000a5000000010000000e0000002bffffffff";
        }
        if (!(phase - 1)) {
            var layer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var menu = layer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (menu.getChildDepthAtPoint(766, 197)) {
                scriptPhase = 2;
                desktopOutgoing = pointer + "000002fe000000c500000001000000010000004bffffffff";
            }
        }
        if (!(phase - 2) * (scriptTerminal.indexOf("; ") + 1)) {
            scriptPhase = 3;
            var command = "./failure.bs";
            if (scriptSyntax) {
                command = "./syntax.bs";
            }
            desktopOutgoing = "fvd1:000000050000000000000000000000000000000000000000" + command;
        }
        if (!(phase - 3) * (scriptTerminal.indexOf(".bs") + 1)) {
            scriptPhase = 4;
            desktopOutgoing = "fvd1:00000004000000000000000d000000010000000000000000";
        }
        var printed = (scriptTerminal.indexOf("Backtrace:") + 1) + !(!scriptSyntax);
        if (!(phase - 4) * printed * scriptMarked * !(desktopLocalActive - scriptEditor)) {
            scriptPhase = 5;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}
