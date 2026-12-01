// Copyright (c) 2026 bhgv
// EN: Send copied placements in publication order with one correlation ticket.
// RU: Передать скопированные положения в порядке публикации с одним билетом запроса.


function collectDesktopGesture() {
    if (desktopDragQueue.length) {
        var maximum = Math.min(16, desktopDragQueue.length);
        var dropCount = 0;
        var dropBytes = "";
        while (maximum - dropCount) {
            var dropEndpoints = _root.desktopGestureEndpoints(desktopDragQueue[dropCount]);
            dropBytes = dropBytes + dropEndpoints;
            dropCount = dropCount + 1;
        }
        desktopWord = dropCount;
        var countWord = _root.encodeDesktopWord();
        desktopOutgoing = "fvd1:00000001000000010001002c" + desktopFrontTicket + countWord + "00000000" + dropBytes;
        desktopDragInFlight = desktopDragQueue[dropCount - 1];
        desktopDragInFlightBase = desktopFrontTicket;
    } else {
        if (desktopResizePending) {
            var resizeEndpoints = _root.desktopGestureEndpoints(desktopResizePlan);
            desktopOutgoing = "fvd1:000000010000000100010025" + desktopFrontTicket + resizeEndpoints;
        }
    }
}
