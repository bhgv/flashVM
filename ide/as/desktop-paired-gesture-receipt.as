// Copyright (c) 2026 bhgv
// EN: Acknowledge local placements and refresh layout once after a burst.
// RU: Подтвердить локальные положения и обновить сцену один раз после серии переносов.


function receiveDesktopDrops() {
    var receiptBase = desktopWire.substr(29, 8);
    var receiptTicket = desktopWire.substr(37, 8);
    var receiptAck = ("0x" + desktopWire.substr(45, 8)) * 1;
    if (!(!desktopDragInFlight) * !(desktopDragInFlight.sequence - receiptAck) *
        !receiptBase.indexOf(desktopFrontTicket) * !(desktopWire.length - 53)) {
        var retired = _root.acknowledgeDesktopDrops(receiptAck);
        desktopFrontTicket = receiptTicket;
        desktopReady = !desktopInkSending;
        if (desktopDropSettle) {
            var stopped = clearTimeout(desktopDropSettle);
        }
        desktopDropRefresh = false;
        var settle = function() {
            desktopDropSettle = 0;
            desktopDropRefresh = true;
        };
        desktopDropSettle = setTimeout(settle, 180);
    } else {
        desktopOutgoing = "fvd1:00000001000000010001002c000000000000000000000000";
    }
}
