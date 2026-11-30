// Copyright (c) 2026 bhgv
// EN: Keep paired palette pointer transitions on their single press path.
// RU: Обработать нажатие палитры единственной командой.

// EN: Pair one palette press with its local release; DisVM admits the visible hit.
// RU: Связать нажатие палитры с локальным отпусканием. DisVM проверяет попадание.
function routeDesktopMenuPointer() {
    var consumed = false;
    var hit = ("0x" + desktopPointerId) * 1;
    var paletteTools = "|64|65|45|66|70|";
    if (!(desktopPointerCode - 1)) {
        if (!(desktopPointerPhase - 1)) {
            desktopMenuTap = false;
            if (paletteTools.indexOf("|" + hit + "|") + 1) {
                desktopMenuTap = true;
                desktopPointerCode = 14;
                desktopPointerOffset = 0 - 1;
                desktopPointerQueued = _root.queueDesktopPointer();
                consumed = true;
            }
            // Palette commands already activate on their press.
            // Команды палитры уже срабатывают на нажатии.
            if (!(Math.max(hit, 72) - hit) * !(Math.min(hit, 87) - hit)) {
                desktopMenuTap = true;
            }
        } else {
            if (desktopMenuTap) {
                consumed = true;
                if (!(desktopPointerPhase - 3)) {
                    desktopMenuTap = false;
                }
            }
        }
    }
    return consumed;
}
