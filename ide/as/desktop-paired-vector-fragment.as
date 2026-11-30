// Copyright (c) 2026 bhgv
// EN: Set up a private, counted geometry stream for one pane.
// RU: Подготовить отдельный поток геометрии панели.


// EN: Collect consecutive validated fragments and hand the full pane payload to the worker.
// RU: Собрать проверенные последовательные фрагменты и передать запись панели потоку.
function recvDesktopVector() {
    if (!(!desktopOpen) * !desktopVectorFailed) {
        desktopVectorChunk = desktopWire.substr(53);
        desktopVectorBytes = 0;
        desktopVectorProbe = 1024;
        while (desktopVectorProbe) {
            if (desktopVectorChunk.substr(desktopVectorBytes + desktopVectorProbe - 1, 1)) {
                desktopVectorBytes = desktopVectorBytes + desktopVectorProbe;
            }
            desktopVectorProbe = Math.floor(desktopVectorProbe / 2);
        }
        desktopVectorOffset = ("0x" + desktopWire.substr(45, 8)) * 1;
        desktopVectorFragmentTicket = desktopWire.substr(29, 8);
        desktopVectorFragmentSlot = desktopWire.substr(37, 8);
        if (Math.abs(desktopVectorFragmentTicket.indexOf(desktopTicket))
            + Math.abs(desktopVectorFragmentSlot.indexOf(desktopVectorSlot))
            + Math.abs(desktopVectorOffset - desktopVectorRead) + !desktopVectorBytes
            + Math.max(0, desktopVectorBytes - desktopVectorRemaining)) {
            desktopVectorFailed = true;
        } else {
            desktopVectorRead = desktopVectorRead + desktopVectorBytes;
            desktopVectorRemaining = desktopVectorRemaining - desktopVectorBytes;
            desktopVectorQueued = desktopVectorChunks.push(desktopVectorChunk);
            if (!desktopVectorRemaining) {
                desktopVectorBuffer = desktopVectorChunks.join("");
                desktopVectorChunks = false;
                desktopVectorPending = true;
                desktopVectorCurveAt = 1;
                if (desktopVectorLastSource) {
                    if (!(Math.abs(desktopVectorLastSource.length - desktopVectorBuffer.length)
                        + Math.abs(desktopVectorLastSource.indexOf(desktopVectorBuffer)))) {
                        desktopVectorCurves = desktopVectorLastCurves;
                    }
                }
                if (!desktopVectorCurves) {
                    desktopVectorTask = _root.prepareDesktopVector(desktopVectorBuffer);
                    var subscribed = desktopVectorTask.onDone(function(reply) {
                        desktopVectorTask = false;
                        if (reply.status + !reply.value) {
                            desktopVectorFailed = true;
                        } else {
                            desktopVectorCurves = reply.value.split("|");
                        }
                    });
                }
            }
        }
    }
}
