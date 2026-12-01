// Copyright (c) 2026 bhgv
// EN: Keep one sleeping ActionScript thread per movable pane.
// RU: Держать отдельный ожидающий поток ActionScript у каждой подвижной панели.

function createDesktopPaneWorker() {
    var command = false;
    var response = false;
    var process = asinc function() {
        var handled = 0;
        var word = function(value) {
            var high = Math.floor(value / 65536);
            var low = value - high * 65536;
            if (Math.max(0, high) - high) {
                high = high + 65536;
            }
            var left = "0000" + high.toString(16);
            var right = "0000" + low.toString(16);
            return left.substr(0 - 4) + right.substr(0 - 4);
        };
        while (true) {
            while (!command + !(command[0] - handled)) {
                var waited = Async.wait();
            }
            var place = command;
            handled = place[0];
            response = [handled, word(place[1]) + word(place[2]) + word(place[3]) +
                word(place[4]) + word(place[5]) + word(place[6]) + word(handled)];
        }
    };
    var paneWorker = [];
    paneWorker.latest = false;
    var subscribed = response.onChangeVarAsinc(function(previous, current) {
        if (!(!paneWorker.latest) * !(paneWorker.latest.sequence - current[0])) {
            var completed = paneWorker.latest;
            paneWorker.latest = false;
            completed.reply = [];
            completed.reply.value = current[1];
            if (paneWorker.retire) {
                var stopped = paneWorker.close();
            }
        }
    });
    paneWorker.submit = function(job) {
        if (paneWorker.task) {
            paneWorker.latest = job;
            command = [job.sequence, job.key, job.x, job.y, job.focus, job.hidden, job.zoom];
        } else {
            job.reply = [];
            job.reply.status = 1;
        }
    };
    paneWorker.close = function() {
        if (paneWorker.task) {
            var cancelled = paneWorker.task.cancel();
            paneWorker.task = false;
        }
    };
    paneWorker.task = process();
    var finished = paneWorker.task.onDone(function(result) {
        paneWorker.task = false;
        var removed = response.onChangeVarAsinc(null);
        if (paneWorker.latest) {
            var abandoned = paneWorker.latest;
            paneWorker.latest = false;
            abandoned.reply = [];
            abandoned.reply.status = 1;
        }
    });
    return paneWorker;
}
