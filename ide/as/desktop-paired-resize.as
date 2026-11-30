// Copyright (c) 2026 bhgv
// EN: Propose a native window extent against the displayed scene ticket.
// RU: Предложить размер окна на основании билета показанного снимка.


// EN: Encode the already bounded native dimensions and preserve them for acknowledgement.
// RU: Закодировать допустимый размер окна и сохранить его до подтверждения.
function sendDesktopResize() {
    if (desktopResizeTask) {
        var cancelled = desktopResizeTask.cancel();
    }
    desktopResizeTask = _root.startDesktopGesture(desktopFrontTicket, false, 0, 0, 0,
        [desktopResizeWidth, desktopResizeHeight]);
}
