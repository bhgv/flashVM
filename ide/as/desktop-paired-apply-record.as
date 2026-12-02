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
        if (!kind.indexOf("0001002b")) {
            desktopBegan = _root.beginDesktopPalette();
        }
        if (!kind.indexOf("0001002c")) {
            var received = _root.receiveDesktopDrops();
        }
        if (!kind.indexOf("0001002e")) {
            var viewport = _root.acknowledgeDesktopViewport();
        }
        if (!kind.indexOf("0001002f")) {
            desktopRecentLabels = desktopWire.substr(53);
            if (desktopInputEnabled * desktopMenuOpen) {
                var drawer = _root.showDesktopMenu(desktopMenuOpen, desktopMenuBody, desktopMenuOffset);
                desktopPresentation = desktopPresentation + 1;
                var presented = hostInput.publishFrame(desktopPresentation, true);
            }
        }
        if (!kind.indexOf("0001002d") * !(desktopWire.length - 53) * !desktopOpen *
            !desktopWire.substr(29, 8).indexOf(desktopFrontTicket)) {
            desktopReady = !desktopInkSending * !desktopDragInFlight;
        }
        if (!kind.indexOf("00010022")) {
            if (desktopPaletteUpdate) {
                desktopPainted = _root.stageDesktopPaletteBatch(desktopWire, desktopPaletteUpdate);
            } else {
                if (desktopOpen) {
                    desktopRecordTicket = desktopWire.substr(29, 8);
                    if (!desktopRecordTicket.indexOf(desktopTicket)) {
                        if (!desktopWire.substr(37, 8).indexOf("00000000")) {
                            desktopPainted = _root.stageDesktopItems(desktopWire);
                        } else {
                            desktopSeen = desktopSeen + 1;
                            desktopStagedOrder = desktopStagedOrder + desktopWire.substr(37, 8);
                            desktopPainted = _root.drawDesktopItem();
                        }
                    }
                }
            }
        }
        if (!kind.indexOf("00010023")) {
            if (desktopPaletteUpdate) {
                desktopEnded = _root.endDesktopPalette(desktopWire, desktopPaletteUpdate);
            } else {
                desktopEnded = _root.endDesktopScene();
            }
        }
        if (!kind.indexOf("00010028")) {
            desktopVectorStarted = _root.beginDesktopVector();
        }
        if (!kind.indexOf("00010029")) {
            desktopVectorQueued = _root.recvDesktopVector();
        }
        if (!kind.indexOf("00010030")) {
            var marked = _root.drawDesktopDiagnostic();
        }
    }
    if (!(!onDesktopRecord) * !desktopSceneEnded * !desktopItemBatch) {
        desktopObserved = _root.onDesktopRecord();
    }
}
