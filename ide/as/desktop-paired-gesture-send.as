// Copyright (c) 2026 bhgv
// EN: Publish completed gesture messages on the event-loop owner in input order.
// RU: Опубликовать готовые сообщения жестов в порядке ввода у владельца цикла.


// EN: Schedule the FIFO head using the latest authoritative ticket. Encode
// the owner's retained endpoint pair if its worker reported failure.
// RU: Подготовить первый жест очереди с текущим билетом Dis. При отказе потока
// закодировать пару координат, сохранённую у владельца.
function collectDesktopGesture() {
    var gesture = false;
    var code = "00010025";
    if (desktopDragQueue.length) {
        gesture = desktopDragQueue[0];
        code = "00010024";
    } else {
        if (desktopResizePending) {
            gesture = desktopResizePlan;
        }
    }
    if (!(!gesture.reply)) {
        var packet = gesture.reply.value;
        if (gesture.reply.status) {
            desktopWord = gesture.sample[0];
            var xWord = _root.encodeDesktopWord();
            desktopWord = gesture.sample[1];
            var yWord = _root.encodeDesktopWord();
            packet = xWord + yWord;
        }
        desktopOutgoing = "fvd1:0000000100000001" + code + desktopFrontTicket + packet + gesture.tail;
        if (gesture.identity) {
            desktopDragInFlight = gesture;
        }
    }
}
