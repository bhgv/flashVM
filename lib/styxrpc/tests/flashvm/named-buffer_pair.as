// Copyright (c) 2026 bhgv
// EN: Fill the two-slot FIFO while DisVM is still waiting on the separate sync port.
// RU: Заполнить двухслотовый FIFO, пока DisVM ждёт на отдельном порту синхронизации.


// EN: Confirm ordered reads and exact writeback to the original ActionScript slot.
// RU: Подтвердить порядок чтения и запись в исходную позицию ActionScript.
function onEnterFrame() {
    if (!bufferedDone) {
        bufferedDone = true;
        var tx = vfs.chan("/fifo-to-dis", 2);
        var rx = vfs.chan("/fifo-to-as", 2);
        var sync = vfs.chan("/fifo-sync");
        var original = "untouched";
        var data = [ref original];
        var graph = vfs.newTable();
        graph.items = data;
        graph.alias = data;
        graph.loop = graph;
        var first = tx.send(ref 2);
        var second = tx.send(graph);
        var writerClosed = tx.delete(); // The FIFO now holds both frames.
        var ready = sync.send("queued"); // Allow DisVM to start reading the FIFO.
        var queuedByDis = sync.recv(); // Its cell issuer and writer have closed.
        var reply = []; // Bind the incoming ref to a member and keep its lease.
        reply.cell = rx.recv();
        var label = rx.recv();
        var readerClosed = rx.delete();
        var updated = sync.recv(); // Limbo wrote through graph.alias[0].
        var confirmed = sync.send(reply.cell + "|" + label + "|" + original);
        var ended = sync.delete();
    }
}
