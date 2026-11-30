// Copyright (c) 2026 bhgv
// EN: Admit geometry fragments and launch an independent plan for each complete pane.
// RU: Принять фрагменты геометрии и запустить отдельную задачу для каждой полной панели.


// EN: Copy counted fragments. The task only fills its own staged job; the
// transport can continue draining the rest of the scene while it runs.
// RU: Собрать фрагменты с длиной. Поток заполняет только свою задачу в снимке,
// а транспорт продолжает принимать остальную сцену.
function recvDesktopVector() {
    if (!(!desktopOpen) * !desktopVectorFailed) {
        var job = desktopVectorReceive;
        var chunk = desktopWire.substr(53);
        var bytes = 0;
        var probe = 1024;
        while (probe) {
            if (chunk.substr(bytes + probe - 1, 1)) {
                bytes = bytes + probe;
            }
            probe = Math.floor(probe / 2);
        }
        var offset = ("0x" + desktopWire.substr(45, 8)) * 1;
        var ticket = desktopWire.substr(29, 8);
        var slot = desktopWire.substr(37, 8);
        if (!job) {
            desktopVectorFailed = true;
        } else {
            if (Math.abs(ticket.indexOf(desktopTicket)) + Math.abs(slot.indexOf(job.slot))
                + Math.abs(offset - desktopVectorRead) + !bytes + Math.max(0, bytes - desktopVectorRemaining)) {
                desktopVectorFailed = true;
            } else {
                desktopVectorRead = desktopVectorRead + bytes;
                desktopVectorRemaining = desktopVectorRemaining - bytes;
                var queued = desktopVectorChunks.push(chunk);
                if (!desktopVectorRemaining) {
                    var source = desktopVectorChunks.join("");
                    desktopVectorChunks = false;
                    desktopVectorReceive = false;
                    job.source = source;
                    var cached = desktopVectorCache[job.index];
                    if (cached) {
                        if (!(cached[0].length - source.length)) {
                            if (!cached[0].indexOf(source)) {
                                job.curves = cached[1];
                            }
                        }
                    }
                    if (!job.curves) {
                        job.task = _root.prepareDesktopVector(source);
                        if (job.task) {
                            var subscribed = job.task.onDone(function(reply) {
                                job.reply = reply;
                                job.task = false;
                            });
                        } else {
                            desktopVectorFailed = true;
                        }
                    }
                    var appended = desktopVectorJobs.push(job);
                }
            }
        }
    }
}
