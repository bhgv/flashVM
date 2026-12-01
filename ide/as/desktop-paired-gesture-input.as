// Copyright (c) 2026 bhgv
// EN: Offer a ready drag transition before terminal and scene work.
// RU: Обработать готовый переход переноса перед транспортом и обновлением сцены.

function onDesktopGesture() {
    if (desktopInputEnabled * desktopFrontWidth) {
        if (!(!desktopActiveDrag) * !hostInput.get("dragKey")) {
            desktopActiveDrag = false;
        }
        var budget = 16;
        var handled = _root.pollDesktopDrag(true);
        while (handled * Math.max(0, budget - 1) * !hostInput.get("dragKey")) {
            budget = budget - 1;
            handled = _root.pollDesktopDrag(true);
        }
    }
}
