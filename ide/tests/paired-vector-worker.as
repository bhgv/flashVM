// Copyright (c) 2026 bhgv
// EN: Check that a vector view is published after detached curve preparation.
// RU: Проверить публикацию векторного снимка после вычисления кривых в отдельном потоке.

// EN: Close after both queued vector plans reach the last acknowledged scene.
// RU: Выйти после отрисовки двух поставленных в очередь планов в последнем снимке.
function onDesktopRecord() {
    var kind = desktopWire.substr(21, 8);
    if (!kind.indexOf("00010029") * !(desktopVectorJobs.length - 2) * !desktopVectorCount) {
        vectorTransferOverlapped = true;
    }
    if (!desktopWire.indexOf("fvd1:00000007000000000001002300000030")) {
        if (!desktopFrontTicket.indexOf("00000030") * !(desktopVectorCount - 2) * vectorTransferOverlapped) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}
