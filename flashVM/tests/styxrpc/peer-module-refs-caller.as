// Copyright (c) 2026 bhgv
// EN: Relay an owner-issued variable reference over a named channel.
// RU: Переслать выданную владельцем ссылку на переменную по именованному каналу.


// EN: Accept the granted reference and check that its returned alias outlives the channel.
// RU: Принять выданную ссылку и проверить возвращённую привязку после закрытия канала.
function onEnterFrame() {
    if (!moduleRefsDone) {
        var ready = os.stat("/module-ref-start");
        var status = ready.join(",");
        if (!status.indexOf("0,")) {
            var start = os.open("/module-ref-start", "w");
            var seed = "";
            var signal = seed.split("");
            var length = signal.push(1);
            var go = start.write(signal);
            var pipe = vfs.chan("/module-ref-work");
            var bindings = [];
            bindings.counter = pipe.recv();
            var before = bindings.counter;
            var sent = pipe.send(ref bindings.counter);
            var proof = pipe.recv();
            bindings.returned = pipe.recv();
            var closed = pipe.delete();
            var startClosed = start.close();
            var changed = bindings.returned;
            bindings.returned = 2147483647;
            var after = bindings.counter;
            var record = "[" + proof + "|" + before + "," + changed + "," + after + "]";
            if (!record.indexOf("[-73|41,-73,2147483647]")) {
                var success = _root.reportPeerResult();
                moduleRefsDone = true;
            }
        }
    }
}
