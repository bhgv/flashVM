// Copyright (c) 2026 bhgv
// EN: Admit a window drag from current hit geometry and send its final placement.
// RU: Допуск перетаскивания по показанной геометрии и отправка конечного положения.


// EN: Select a table pane or MDI root. Allow a raise without capture only for
// ordinary dispatch. Native code consumes all subsequent motion samples.
// RU: Найти панель или корень MDI. Поднимать без захвата только при обычной
// обработке. Последующие движения обрабатывает нативный код.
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
                if (desktopActiveDrag.task) {
                    // A native interruption may have canceled the unsampled press in this turn.
                    // Нативный переход мог отменить предыдущее нажатие в этом же проходе.
                    var cancelled = desktopActiveDrag.task.cancel();
                }
                desktopDragSequence = desktopDragSequence + 1;
                desktopActiveDrag = _root.startDesktopGesture(desktopPointerId, desktopDragSequence,
                    Math.floor(desktopPointerX), Math.floor(desktopPointerY), desktopPointerCode, false);
                desktopActiveDrag.pane = pane;
                desktopActiveDrag.key = pane._dragRasterKey;
                desktopMenuTap = false;
            }
        }
    }
    return started;
}
