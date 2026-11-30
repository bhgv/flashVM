// Copyright (c) 2026 bhgv
// EN: Commit one native window drop.
// RU: Зафиксировать перенос окна.


// EN: Send one checked endpoint pair on the ordinary pointer channel.
// RU: Отправить начальную и конечную позиции одним запросом указателя.
function finishDesktopDrag(key) {
    desktopPointerX = hostInput.get("x");
    desktopPointerY = hostInput.get("y");
    desktopPointerPhase = 3;
    desktopPointerCode = 13;
    desktopPointerOffset = 0 - 1;
    desktopWord = key;
    desktopEncoded = _root.encodeDesktopWord();
    desktopPointerId = desktopHexWord;
    desktopPointerQueued = _root.queueDesktopPointer();
    desktopWord = desktopDragX;
    desktopEncoded = _root.encodeDesktopWord();
    desktopOutgoing = desktopOutgoing + desktopHexWord;
    desktopWord = desktopDragY;
    desktopEncoded = _root.encodeDesktopWord();
    desktopOutgoing = desktopOutgoing + desktopHexWord;
    desktopWord = desktopDragMode;
    desktopEncoded = _root.encodeDesktopWord();
    desktopOutgoing = desktopOutgoing + desktopHexWord;
}
