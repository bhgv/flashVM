// Copyright (c) 2026 bhgv
// EN: Synchronize text clipboard actions on the paired desktop input owner.
// RU: Согласовать текстовый буфер обмена на владельце ввода парного стола.

desktopClipboardRevision = 0; // Publication count for queued editor paste ordering.


// EN: Retain a valid copy locally and send it to the OS if the gesture supplied a ticket.
// RU: Сохранить текст локально и передать его системе, если жест дал разрешение.
publishDesktopClipboard = function(text, ticket) {
    var copied = false;
    if (text) {
        desktopEditorClipboard = text;
        desktopClipboardRevision = desktopClipboardRevision + 1;
    }
    if (ticket) {
        copied = hostInput.writeClipboard(ticket, text);
    }
    return copied;
};


// EN: Copy from an immediate UI control while its native gesture is still active.
// RU: Скопировать из элемента интерфейса во время обработки нативного жеста.
copyDesktopClipboard = function(text) {
    var ticket = 0;
    if (hostInput.reserveClipboardWrite) {
        ticket = hostInput.reserveClipboardWrite();
    }
    var copied = _root.publishDesktopClipboard(text, ticket);
    return copied;
};


// EN: Read system text on a paste gesture, falling back only without a native offer.
// RU: Прочитать системный текст по жесту вставки. Без нативного ввода взять локальный.
readDesktopClipboard = function() {
    var text = undefined;
    if (hostInput.readClipboard) {
        text = hostInput.readClipboard();
    }
    if (text == undefined) {
        text = desktopEditorClipboard;
    }
    return text;
};
