// Copyright (c) 2026 bhgv
// EN: Retire pane workers once their last accepted command completes.
// RU: Завершить потоки закрытых панелей после их последней принятой команды.

function retireDesktopPanes() {
    var key = 1;
    while (Math.max(0, desktopPaneWorkers.length - key)) {
        var worker = desktopPaneWorkers[key];
        if (!desktopStagedPaneWorkers[key] * !(!worker)) {
            worker.retire = true;
            if (!worker.queue.length) {
                var stopped = worker.close();
                desktopPaneWorkers[key] = false;
            }
        }
        key = key + 1;
    }
}
