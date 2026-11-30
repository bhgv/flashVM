// Copyright (c) 2026 bhgv
// EN: Start a detached worker for one copied drag or resize transaction.
// RU: Запустить отдельный поток для одного переноса или изменения размеров.


// EN: Preserve the originating ticket and pane. A drag receives its release
// in a lexical binding. A resize encodes only its extent and gets its ticket on send.
// RU: Сохранить исходный билет и панель. Перенос получает отпускание через
// лексическую привязку. Изменение размера кодирует размер и получает билет при отправке.
function startDesktopGesture(ticket, identity, startX, startY, mode, sample) {
    var plan = asinc function(viewTicket, pane, originX, originY, contact) {
        var word = function(value) {
            var padded = "00000000" + value.toString(16);
            return padded.substr(0 - 8);
        };
        while (!sample) {
            var waited = Async.wait();
        }
        var packet = word(sample[0]) + word(sample[1]);
        if (pane) {
            packet = "fvd1:000000010000000100010024" + viewTicket + packet
                + "000000030000000d" + pane + "ffffffff" + word(originX) + word(originY) + word(contact);
        }
        return packet;
    };
    if (identity) {
        desktopDragRelease = function(x, y) {
            sample = [x, y];
        };
    }
    var worker = plan(ticket, identity, startX, startY, mode);
    var generation = 0;
    if (identity) {
        desktopDragGeneration = desktopDragGeneration + 1;
        generation = desktopDragGeneration;
        desktopDragResult = false;
    } else {
        desktopResizeGeneration = desktopResizeGeneration + 1;
        generation = desktopResizeGeneration;
        desktopResizeResult = false;
    }
    var subscribed = _root.watchDesktopGestureResult(worker, identity, generation);
    return worker;
}
