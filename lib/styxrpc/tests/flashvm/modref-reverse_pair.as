// Copyright (c) 2026 bhgv
// EN: Receive and relay references originated by their Limbo owner.
// RU: Принять и переслать ссылки, выданные их владельцем Limbo.


// EN: Relay the held export, followed by a fresh reference after its replacement.
// RU: Переслать открытый экспорт, затем новую ссылку после его замены.
function onEnterFrame() {
    if (!moduleExchangeDone) {
        var pipe = vfs.chan("/dis-module-refs", 0);
        var bindings = [];
        bindings.writable = pipe.recv();
        bindings.observer = pipe.recv();
        var before = bindings.writable + 0;
        var first = pipe.send(ref bindings.writable);
        var second = pipe.send(ref bindings.observer);
        bindings.returned = pipe.recv();
        bindings.readOnly = pipe.recv();
        var high = bindings.returned + 0;
        bindings.returned = 0 - 2147483647 - 1;
        var low = bindings.readOnly + 0;
        var proof = before + "," + high + "," + low;
        var sent = pipe.send(proof);
        var closed = pipe.delete();
        moduleExchangeDone = true;
    }
    if (!replacementExchangeDone) {
        var marker = os.stat("/module-ref-replacement");
        var status = marker.join(",");
        if (!status.indexOf("0,")) {
            var replacement = os.chan("/dis-module-replacement", 0);
            var fresh = replacement.recv();
            var value = fresh;
            var seen = replacement.send("value=" + value);
            var sentRef = replacement.send(ref fresh);
            var retired = replacement.delete();
            replacementExchangeDone = true;
        }
    }
}
