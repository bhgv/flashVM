// Copyright (c) 2026 bhgv
// EN: Stage and publish drawer and toolbar changes on a retained desktop scene.
// RU: Подготовить и показать изменения палитры на существующей сцене desktop.


// EN: Replace the toolbar styles and swap the visible drawer at EndView.
// wire is the EndView record. update owns the hidden drawer.
// RU: Обновить оформление кнопок и заменить палитру по EndView. Дерево окон
// остаётся у владельца текущей сцены. wire — EndView, update владеет
// скрытым клипом.
function endDesktopPalette(wire, update) {
    if (update.valid * !(update.seen - update.count) *
        !(wire.length - 53) * !wire.substr(29, 8).indexOf(update.ticket) *
        !wire.substr(37, 16).indexOf("0000000000000000")) {
        var paletteRail = desktopFront.getInstanceAtDepth(4);
        var paletteButtonIndex = 0;
        while (update.buttons.length - paletteButtonIndex) {
            desktopWire = update.buttons[paletteButtonIndex];
            var item = ("0x" + desktopWire.substr(37, 8)) * 1;
            var paletteOldButton = paletteRail["item" + item];
            var painted = _root.drawDesktopItem(paletteRail, paletteOldButton.getDepth());
            paletteOldButton = false;
            paletteButtonIndex = paletteButtonIndex + 1;
        }
        paletteRail = false;
        desktopWire = wire;
        var removed = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth)
            .getInstanceAtDepth(desktopFrontPaletteDepth).removeMovieClip();
        update.clip._visible = true;
        desktopFrontPaletteDepth = update.depth;
        desktopFrontTicket = update.ticket;
        desktopPaletteUpdate = false;
        desktopReady = !desktopInkSending * !desktopDragInFlight;
        if (desktopInputEnabled) {
            desktopPresentation = desktopPresentation + 1;
            desktopPresented = hostInput.publishFrame(desktopPresentation);
        }
    } else {
        var discarded = _root.discardDesktopPalette();
        // Request a full view after consuming this transaction's EndView.
        // Запросить полный снимок после получения EndView этой транзакции.
        desktopOutgoing = "fvd1:00000001000000010001002b000000000000000000000000";
    }
}
