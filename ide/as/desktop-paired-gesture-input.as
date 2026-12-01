// Copyright (c) 2026 bhgv
// EN: Offer a ready drag transition before terminal and scene work.
// RU: Обработать готовый переход переноса перед транспортом и обновлением сцены.

function onDesktopGesture() {
    if (desktopInputEnabled * desktopFrontWidth) {
        if (!(!desktopActiveDrag) * !hostInput.get("dragKey")) {
            desktopActiveDrag = false;
        }
        var handled = _root.pollDesktopDrag(true);
    }
}
