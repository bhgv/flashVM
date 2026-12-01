// Copyright (c) 2026 bhgv
// EN: Retire mirrored placements while keeping the local MovieClip tree.
// RU: Удалить подтверждённые положения и сохранить локальное дерево MovieClip.


function receiveDesktopDrops() {
    var receiptBase = desktopWire.substr(29, 8);
    var receiptTicket = desktopWire.substr(37, 8);
    var receiptAck = ("0x" + desktopWire.substr(45, 8)) * 1;
    if (!(!desktopDragInFlight) * !(desktopDragInFlight.sequence - receiptAck) *
        !receiptBase.indexOf(desktopDragInFlightBase) * !(desktopWire.length - 53)) {
        var retired = _root.acknowledgeDesktopDrops(receiptAck);
        desktopFrontTicket = receiptTicket;
        desktopReady = !desktopInkSending;
    } else {
        desktopOutgoing = "fvd1:00000001000000010001002c000000000000000000000000";
    }
}
