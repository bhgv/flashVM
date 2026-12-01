// Copyright (c) 2026 bhgv
// EN: Keep one sleeping ActionScript thread per movable pane.
// RU: Держать отдельный ожидающий поток ActionScript у каждой подвижной панели.

function createDesktopPaneWorker() {
    var command = false;
    var response = false;
    var process = asinc function() {
        var handled = 0;
        var word = function(value) {
            var padded = "00000000" + value.toString(16);
            return padded.substr(0 - 8);
        };
        while (true) {
            while (!command + !(command[0] - handled)) {
                var waited = Async.wait();
            }
            handled = command[0];
            response = [handled, word(command[4]) + word(command[5]) +
                command[6] + word(handled) + word(command[1]) + word(command[2]) + word(command[3])];
        }
    };
    var paneWorker = [];
    paneWorker.queue = [];
    var sendNext = function() {
        var job = paneWorker.queue[0];
        command = [job.sequence, job.startX, job.startY, job.mode,
            job.sample[0], job.sample[1], job.identity];
    };
    var subscribed = response.onChangeVarAsinc(function(previous, current) {
        if (paneWorker.queue.length * !(paneWorker.queue[0].sequence - current[0])) {
            var completed = paneWorker.queue.shift();
            completed.reply = [];
            completed.reply.value = current[1];
            if (paneWorker.queue.length) {
                var next = sendNext();
            } else {
                if (paneWorker.retire) {
                    var stopped = paneWorker.close();
                }
            }
        }
    });
    paneWorker.submit = function(job) {
        if (paneWorker.task) {
            var queued = paneWorker.queue.push(job);
            if (!(queued - 1)) {
                var next = sendNext();
            }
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
        while (paneWorker.queue.length) {
            var abandoned = paneWorker.queue.shift();
            abandoned.reply = [];
            abandoned.reply.status = 1;
        }
    });
    return paneWorker;
}
