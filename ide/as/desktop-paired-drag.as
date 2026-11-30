// Copyright (c) 2026 bhgv
// EN: Admit a window drag from current hit geometry and send its final placement.
// RU: Допуск перетаскивания по показанной геометрии и отправка конечного положения.


// EN: Select a table pane or MDI root. Native code captures subsequent motions.
// RU: Найти панель или корень MDI на столе. Дальнейшие движения захватит нативный код.
function startDesktopDrag() {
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
            if (started + !(pane._dragRasterKey - (("0x" + desktopPointerId) * 1))) {
                var raised = _root.raiseDesktopWindow(pane);
            }
            if (started) {
                desktopWord = pane._dragRasterKey;
                desktopDragEncoded = _root.encodeDesktopWord();
                if (desktopDragTask) {
                    var cancelled = desktopDragTask.cancel();
                }
                desktopDragIdentity = desktopHexWord;
                desktopDragOriginX = Math.floor(desktopPointerX);
                desktopDragOriginY = Math.floor(desktopPointerY);
                desktopDragContact = desktopPointerCode;
                desktopDragTask = _root.startDesktopGesture(desktopFrontTicket, desktopDragIdentity,
                    desktopDragOriginX, desktopDragOriginY, desktopDragContact, false);
            }
        }
    }
    return started;
}
