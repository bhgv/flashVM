// Copyright (c) 2026 bhgv
// EN: Stage and publish drawer and toolbar changes on a retained desktop scene.
// RU: Подготовить и показать изменения палитры на существующей сцене desktop.


// EN: Admit PaletteView against the currently displayed ticket. Build into a
// hidden drawer until that update's exact items and EndView have arrived.
// RU: Принять PaletteView для показанного билета. Собрать палитру скрыто до
// получения всех записей и её EndView.
function beginDesktopPalette() {
    var discarded = _root.discardDesktopPalette();
    var base = desktopWire.substr(29, 8);
    var ticket = desktopWire.substr(37, 8);
    var count = ("0x" + desktopWire.substr(45, 8)) * 1;
    var update = [];
    update.valid = false;
    // One body, one tip, sixteen commands, one legend, and two toolbar buttons.
    // Фон, указатель, шестнадцать команд, легенда и две кнопки панели.
    var limit = 21;
    if (!desktopOpen * desktopFrontWidth * !(desktopWire.length - 53) * !base.indexOf(desktopFrontTicket) *
        Math.max(0, ("0x" + ticket) * 1 - ("0x" + base) * 1) *
        count * !(Math.min(count, limit) - count)) {
        update.ticket = ticket;
        update.count = count;
        update.depth = 3 - desktopFrontPaletteDepth;
        update.seen = 0;
        update.ids = "|";
        update.buttons = [];
        update.valid = true;
        update.clip = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth)
            .createEmptyMovieClip("drawer" + update.depth, update.depth);
        update.clip._visible = false;
    }
    // [GC:] Keep the transaction until EndView, even when it must be discarded.
    // [GC:] Удержать транзакцию до EndView, даже если её нужно отбросить.
    desktopPaletteUpdate = update;
    update = false;
}
