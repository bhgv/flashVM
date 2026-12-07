// Copyright (c) 2026 bhgv
// EN: Verify live worker records and a private FIFO without an attached peer.
// RU: Проверить живые записи потоков и частную очередь без внешней сессии.


// EN: Exchange a live ref with a worker, then leave a pending worker for teardown.
// RU: Обменяться живой ссылкой с потоком и оставить ожидание для проверки закрытия.
function onEnterFrame() {
    if (!localChannelChecked) {
        var channelPort = new Channel();
        var value = [15];
        var job = thread.runSuspended("editPeerCell", [ref value[0], "payload", channelPort.token]);
        var started = job.start();
        var message = channelPort.recv();
        var reply = job.join();
        var closed = channelPort.close();
        reply[0] = 81;
        var before = reply[1];
        reply[1] = "joined";
        var proof = message + "|" + value[0] + "|" + before + "|" + reply[1] + "|" + reply[2] + "|" + reply[3] + "|";

        var waitingPort = new Channel(1);
        var waiting = _root.waitLocalChannel(waitingPort.token);
        var remaining = 500;
        while (remaining) {
            if (waitingPort.waitingRecvs()) {
                remaining = 0;
            } else {
                var slept = thread.sleepMs(1);
                remaining = remaining - 1;
            }
        }
        if (proof.indexOf("98|81|worker|joined|15|payload|")) {
            var invalidProof = waitingPort.capacity(0 - 1);
        }
        if (!waitingPort.waitingRecvs()) {
            var invalidWait = waitingPort.capacity(0 - 1);
        }
        var ownerClosed = waitingPort.close();
        localChannelChecked = true;
    }
}
