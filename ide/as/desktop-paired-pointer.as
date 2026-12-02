// Copyright (c) 2026 bhgv
// EN: Propose a pointer target from the committed MovieClip tree and shaped TextField.
// RU: Предложить цель указателя по показанным MovieClip и раскладке TextField.


// EN: Hit a visible child at the host's logical pixel and send the current Dis ticket.
// RU: Найти видимую панель в логических пикселях и отправить текущий билет Dis.
function sendDesktopPointer() {
    var drop = hostInput.get("dragDrop");
    var handled = !(!drop);
    if (drop) {
        var finished = _root.finishDesktopDrag(drop);
    } else {
        desktopPointerX = hostInput.get("x");
        desktopPointerY = hostInput.get("y");
        desktopPicked = _root.pickDesktopPane();
        handled = _root.routeDesktopMenuPointer();
    }
    if (!handled) {
        handled = _root.routeDesktopEditorPointer(desktopPointerPhase, desktopPointerCode,
            desktopPointerX, desktopPointerY);
    }
    if (!handled) {
        desktopPointerOffset = 0 - 1;
        var vector = !(!desktopPointerPane) * (desktopFrontVectorSlots.indexOf("|" + desktopPointerId + "|") + 1);
        var control = false;
        if (vector) {
            control = _root.routeDesktopVectorControl();
        }
        if (!control) {
            handled = _root.startDesktopDrag(true);
            if (!handled) {
                if (vector) {
                    var mapped = _root.routeDesktopVectorPointer();
                } else {
                    if (!(!desktopPointerPane) * !(desktopPointerCode - 1)) {
                        var scalar = desktopPointerPane.getTextScalarAtPoint(2, desktopPointerX, desktopPointerY);
                        if (scalar + 1) {
                            var caption = desktopPointerPane.getInstanceAtDepth(1);
                            if (caption) {
                                desktopPointerOffset = scalar + caption.getScalarCount() + 1;
                            }
                        }
                    }
                }
                desktopInkConsumed = false;
                if (!(desktopPointerCode - 1)) {
                    var routed = _root.routeDesktopInk();
                }
                handled = desktopInkConsumed;
            }
        }
    }
    if (!handled) {
        var queued = _root.queueDesktopPointer();
    }
}
