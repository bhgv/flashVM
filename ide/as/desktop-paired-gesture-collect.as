// Copyright (c) 2026 bhgv
// EN: Send ready placements in publication order with one correlation ticket.
// RU: Передать готовые положения в порядке публикации с одним билетом запроса.


function collectDesktopGesture() {
    if (desktopDragQueue.length) {
        var dropCount = 0;
        var dropBytes = "";
        var readyDrop = desktopDragQueue[0];
        while (Math.max(0, Math.min(16, desktopDragQueue.length) - dropCount) * !(!readyDrop.reply)) {
            var dropEndpoints = _root.desktopGestureEndpoints(readyDrop);
            dropBytes = dropBytes + dropEndpoints;
            dropCount = dropCount + 1;
            readyDrop = desktopDragQueue[dropCount];
        }
        if (dropCount) {
            desktopWord = dropCount;
            var countWord = _root.encodeDesktopWord();
            desktopOutgoing = "fvd1:00000001000000010001002c" + desktopFrontTicket + countWord + "00000000" + dropBytes;
            desktopDragInFlight = desktopDragQueue[dropCount - 1];
            desktopDragInFlightBase = desktopFrontTicket;
        }
    } else {
        if (desktopResizePending * !(!desktopResizePlan.reply)) {
            var resizeEndpoints = _root.desktopGestureEndpoints(desktopResizePlan);
            desktopOutgoing = "fvd1:000000010000000100010025" + desktopFrontTicket + resizeEndpoints;
        }
    }
}
