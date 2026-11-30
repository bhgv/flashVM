// Copyright (c) 2026 bhgv
// EN: Apply one credited wire record to the current desktop transaction.
// RU: Применить одну запись транспорта к текущему снимку desktop.

// EN: Use the current wire record to update the invisible scene or publish EndView.
// RU: По текущей записи обновить скрытый снимок или опубликовать его по EndView.
function applyDesktopRecord() {
    if (!desktopWire.indexOf("fvd1:0000000700000000")) {
        var kind = desktopWire.substr(21, 8);
        if (!kind.indexOf("00010021")) {
            desktopBegan = _root.beginDesktopScene();
        }
        if (!kind.indexOf("00010022") * !(!desktopOpen)) {
            desktopRecordTicket = desktopWire.substr(29, 8);
            if (!desktopRecordTicket.indexOf(desktopTicket)) {
                desktopSeen = desktopSeen + 1;
                desktopStagedOrder = desktopStagedOrder + desktopWire.substr(37, 8);
                desktopPainted = _root.drawDesktopItem();
            }
        }
        if (!kind.indexOf("00010023")) {
            desktopEnded = _root.endDesktopScene();
        }
        if (!kind.indexOf("00010028")) {
            desktopVectorStarted = _root.beginDesktopVector();
        }
        if (!kind.indexOf("00010029")) {
            desktopVectorQueued = _root.recvDesktopVector();
        }
    }
    if (!(!onDesktopRecord) * !desktopSceneEnded) {
        desktopObserved = _root.onDesktopRecord();
    }
}
