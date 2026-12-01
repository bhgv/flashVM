// Copyright (c) 2026 bhgv
// EN: Admit a window drag from current hit geometry and send its final placement.
// RU: Допуск перетаскивания по показанной геометрии и отправка конечного положения.


// EN: Select a table pane or MDI root. If no capture starts, a body press
// can still raise the pane and stays available to the document handler.
// RU: Найти панель или корень MDI. Без захвата нажатие в теле может поднять
// панель и остаётся доступным обработчику документа.
function startDesktopDrag(raiseOnMiss) {
    var started = false;
    if (!(!desktopPointerPane) * !(desktopPointerPhase - 1)) {
        var pane = desktopPointerPane;
        if (!pane._dragRasterKey) {
            pane = pane._parent;
        }
        if (pane._dragRasterKey * (!(desktopPointerCode - 1) + !(desktopPointerCode - 6))) {
            var margin = 30;
            if (!(pane._dragRasterKey - (("0x" + desktopPointerId) * 1))) {
                if (desktopFrontVectorSlots.indexOf("|" + desktopPointerId + "|") + 1) {
                    margin = 75;
                }
            }
            // Shelf bounds have the same canvas coordinates as Idedocking.inside.
            // Границы полки заданы в тех же координатах, что и в Idedocking.inside.
            started = hostInput.drag(pane._dragRasterKey, desktopPointerX, desktopPointerY, margin, 80, 48);
            if (started + raiseOnMiss * !(pane._dragRasterKey - (("0x" + desktopPointerId) * 1))) {
                var raised = _root.raiseDesktopWindow(pane, true);
            }
            if (started) {
                desktopActiveDrag = [];
                desktopActiveDrag.startX = Math.floor(desktopPointerX);
                desktopActiveDrag.startY = Math.floor(desktopPointerY);
                desktopActiveDrag.titleKey = !(desktopPointerCode - 1) *
                    _root.desktopTitleAt(desktopPointerX, desktopPointerY);
                var hit = ("0x" + desktopPointerId) * 1;
                desktopActiveDrag.focus = hit * !(Math.max(8, hit) - 8);
                desktopActiveDrag.pane = pane;
                desktopActiveDrag.key = pane._dragRasterKey;
                desktopMenuTap = false;
            }
        }
    }
    return started;
}
