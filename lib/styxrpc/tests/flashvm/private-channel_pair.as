// Copyright (c) 2026 bhgv
// EN: Exchange a large mixed record with Limbo and leave one recv waiting for disconnect.
// RU: Обменяться большой смешанной записью с Limbo и оставить recv до отключения.


// EN: Give Limbo an opaque token and use its return token for the opposite direction.
// RU: Передать Limbo непрозрачный жетон и принять его жетон для обратного направления.
function onEnterFrame() {
    if (!verified) {
        var sync = vfs.chan("/private-sync");
        var outgoing = new Channel(1);
        var advertised = sync.send(outgoing.token);
        var returnToken = sync.recv();
        var incoming = new Channel(returnToken);

        var text = "0123456789abcdef";
        var doubling = 16;
        while (doubling) {
            text = text + text;
            doubling = doubling - 1;
        }
        var owner = [15];
        var sent = outgoing.send([ref owner[0], text]);
        var reply = incoming.recv();
        var proof = owner[0] + "|" + reply[0] + "|";
        var echo = reply[1];
        if (proof.indexOf("41|41|")) {
            var wrongReference = incoming.capacity(0 - 1);
        }
        if (echo.indexOf(text)) {
            var wrongText = incoming.capacity(0 - 1);
        }
        if (text.indexOf(echo)) {
            var longText = incoming.capacity(0 - 1);
        }
        reply[0] = 81;
        var closed = outgoing.close();
        var delivered = sync.send("released");
        var waiting = _root.waitPrivateChannel(returnToken);
        var budget = 500;
        while (budget) {
            if (incoming.waitingRecvs()) {
                budget = 0;
            } else {
                var elapsed = thread.sleepMs(1);
                budget = budget - 1;
            }
        }
        if (!incoming.waitingRecvs()) {
            var failedWait = incoming.capacity(0 - 1);
        }
        var confirmed = sync.send("waiting");
        verified = true;
    }
}
