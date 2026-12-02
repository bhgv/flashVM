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
    if (!kind.indexOf("00010022") * !desktopWire.substr(37, 16).indexOf("0000000100000000")) {
        buildErrorAS = !desktopWire.substr(125).indexOf("/source.as2\n");
    }
    if (!kind.indexOf("00010023")) {
        var phase = buildErrorPhase;
        var pointer = "fvd1:000000010000000100010024" + desktopFrontTicket;
        var key = "fvd1:0000000400000000000000";
        if (!phase * !buildErrorAS) {
            buildErrorPhase = 1;
            desktopOutgoing = pointer + "000003a4000000a5000000010000000e0000002bffffffff";
        }
        if (!phase * buildErrorAS) {
            buildErrorPhase = 2;
            desktopOutgoing = key + "76000000010000000000000000";
        }
        if (!(phase - 1)) {
            var layer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var menu = layer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (menu.getChildDepthAtPoint(766, 165)) {
                buildErrorPhase = 2;
                desktopOutgoing = pointer + "000002fe000000a5000000010000000100000048ffffffff";
            }
        }
        if (buildErrorObserved * !(desktopLocalActive - buildErrorSlot)) {
            if (!(phase - 2)) {
                originalErrorSlot = buildErrorSlot;
                buildErrorPhase = 3;
                desktopOutgoing = key + "77000000010000000000000000";
            }
            if (!(phase - 3) * !(buildErrorSlot - originalErrorSlot)) {
                buildErrorPhase = 4;
                desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            }
        }
    }
}
