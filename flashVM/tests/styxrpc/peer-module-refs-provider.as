// Copyright (c) 2026 bhgv
// EN: Send a reference to an owned variable and receive it back on the owner VM.
// RU: Выдать ссылку на свою переменную и принять её обратно в VM-владельце.


// EN: Start when the caller is ready and verify that the returned alias updates storage.
// RU: Начать обмен, когда получатель готов, и проверить запись через возвращённую ссылку.
function onEnterFrame() {
    if (!modulePublished) {
        Math.exportCounter = 41;
        var start = _root.startModuleRefs;
        modulePublished = vfs.newNode("/module-ref-start", "w", start);
    }
    if (moduleRefReady) {
        if (!finishedTransfer) {
            var pipe = os.chan("module-ref-work");
            var offered = pipe.send(ref Math.exportCounter);
            var bindings = [];
            bindings.local = pipe.recv();
            bindings.local = 0 - 73;
            var after = Math.exportCounter;
            var reply = pipe.send(after);
            var first = pipe.send(ref bindings.local);
            var closed = pipe.delete();
            finishedTransfer = true;
        }
    }
}
