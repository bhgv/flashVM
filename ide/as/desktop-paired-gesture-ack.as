// Copyright (c) 2026 bhgv
// EN: Retire acknowledged drag transactions in FIFO order.
// RU: Удалить подтверждённые переносы в порядке очереди.


function acknowledgeDesktopDrops(acknowledged) {
    while (desktopDragQueue.length * !Math.max(0, desktopDragQueue[0].sequence - acknowledged)) {
        var committed = desktopDragQueue.shift();
    }
    if (!(!desktopDragInFlight) * !Math.max(0, desktopDragInFlight.sequence - acknowledged)) {
        desktopDragInFlight = false;
    }
}
