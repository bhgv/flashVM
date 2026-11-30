// Copyright (c) 2026 bhgv
// EN: Recover an unsent gesture when its detached encoder reports an error.
// RU: Восстановить неотправленный жест при ошибке отделённого кодирования.


// EN: Encode the stored input once. A worker only builds bytes and cannot have
// sent the packet, so this path cannot duplicate a command.
// RU: Один раз закодировать сохранённый ввод. Поток только готовит байты,
// поэтому восстановление не дублирует команду.
function recoverDesktopGesture(drag) {
    if (drag) {
        desktopPointerX = desktopDragEndX;
        desktopPointerY = desktopDragEndY;
        desktopPointerPhase = 3;
        desktopPointerCode = 13;
        desktopPointerOffset = 0 - 1;
        desktopPointerId = desktopDragIdentity;
        var queued = _root.queueDesktopPointer();
        desktopWord = desktopDragOriginX;
        var first = _root.encodeDesktopWord();
        desktopOutgoing = desktopOutgoing + desktopHexWord;
        desktopWord = desktopDragOriginY;
        var second = _root.encodeDesktopWord();
        desktopOutgoing = desktopOutgoing + desktopHexWord;
        desktopWord = desktopDragContact;
        var mode = _root.encodeDesktopWord();
        desktopOutgoing = desktopOutgoing + desktopHexWord;
    } else {
        desktopWord = desktopResizeWidth;
        var width = _root.encodeDesktopWord();
        var widthWord = desktopHexWord;
        desktopWord = desktopResizeHeight;
        var height = _root.encodeDesktopWord();
        desktopOutgoing = "fvd1:000000010000000100010025" + desktopFrontTicket + widthWord + desktopHexWord;
    }
}
