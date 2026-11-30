// Copyright (c) 2026 bhgv
// EN: Start a detached worker for one copied drag or resize transaction.
// RU: Запустить отдельный поток для одного переноса или изменения размеров.


// EN: Preserve the originating ticket and pane. A drag receives its release
// in a lexical binding; a resize already has its complete target extent.
// RU: Сохранить исходный билет и панель. Перенос получает отпускание через
// лексическую привязку. Изменение размера уже имеет конечные размеры.
function startDesktopGesture(ticket, identity, startX, startY, mode, size) {
    var sample = size;
    var plan = asinc function(viewTicket, pane, originX, originY, contact) {
        var word = function(value) {
            var padded = "00000000" + value.toString(16);
            return padded.substr(0 - 8);
        };
        while (!sample) {
            var waited = Async.wait();
        }
        var packet = "fvd1:0000000100000001000100";
        if (pane) {
            packet = packet + "24" + viewTicket + word(sample[0]) + word(sample[1])
                + "000000030000000d" + pane + "ffffffff" + word(originX) + word(originY) + word(contact);
        } else {
            packet = packet + "25" + viewTicket + word(sample[0]) + word(sample[1]);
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
    var subscribed = worker.onDone(function(result) {
        if (identity) {
            if (!(desktopDragGeneration - generation)) {
                desktopDragResult = result;
            }
        } else {
            if (!(desktopResizeGeneration - generation)) {
                desktopResizeResult = result;
            }
        }
    });
    return worker;
}
