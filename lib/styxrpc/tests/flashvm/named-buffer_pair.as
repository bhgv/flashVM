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
        var sync = vfs.chan("/fifo-sync", 0);
        var original = "untouched";
        var data = [ref original];
        var graph = vfs.newTable();
        graph.items = data;
        graph.alias = data;
        graph.loop = graph;
        var standard = vfs.chan("/record-default");
        var fromDis = standard.recv();
        var response = standard.send(fromDis + "-as");
        var standardClosed = standard.delete();
        var first = tx.send(ref 2);
        var second = tx.send(graph);
        var writerClosed = tx.delete(); // The FIFO now holds both frames.
        var ready = sync.send("queued"); // Allow DisVM to start reading the FIFO.
        var queuedByDis = sync.recv(); // Its cell issuer and writer have closed.
        var inspected = rx.recv(channel.SRECORD);
        var saved = inspected.nested()[0].data();
        inspected = null;
        var label = rx.recv();
        var readerClosed = rx.delete();
        var replay = vfs.chan("/fifo-replay", 1);
        var replayed = replay.send(saved);
        var reply = [];
        reply.cell = replay.recv();
        var replayClosed = replay.delete();
        var updated = sync.recv(); // Limbo wrote through graph.alias[0].
        var confirmed = sync.send(reply.cell + "|" + label + "|" + original);
        // Exercise the three send paths and inspect the reflected nested record.
        var recordsTx = vfs.chan("/srecord-to-dis", 6, "srecord");
        var recordsRx = vfs.chan("/srecord-to-as", 5, "mixed");
        var child = vfs.srecord(12, [0, 255]);
        var tail = vfs.srecord(4, [79, 75]);
        var childBytes = child.bytes();
        var tailBytes = tail.bytes();
        var nestedBytes = childBytes.concat(tailBytes);
        var frame = vfs.srecord(13, nestedBytes);
        var typedSent = recordsTx.send("OK");
        var bytesSent = recordsTx.send([0, 255], channel.SRECORD_DATA);
        var recordSent = recordsTx.send(frame.bytes(), channel.SRECORD);
        var extracted = tail.data();
        var extractedSent = recordsTx.send(extracted);
        var wireVector = ["from Flash", ref original];
        var vectorSent = recordsTx.send(wireVector);
        var wireStructure = vfs.newTable();
        wireStructure.alias = data;
        wireStructure.items = data;
        wireStructure.loop = wireStructure;
        var structureSent = recordsTx.send(wireStructure);
        var textReply = recordsRx.recv();
        var byteReply = recordsRx.recv(channel.SRECORD_DATA);
        byteReply[0] = 1; // An inspection view retains the original byte.
        byteReply.crcWidth = 0;
        var echo = recordsRx.recv(channel.SRECORD);
        var children = echo.nested();
        var firstChild = children[0];
        var secondChild = children[1];
        var firstData = firstChild.data();
        var secondData = secondChild.data();
        var answer = textReply + "|" + byteReply.typeName + "|" + byteReply[0] + "|" +
            byteReply.crcWidth + "|" + byteReply.length + "|" + echo[0] + "|" + frame[0] + "|" +
            echo.crc + "|" + frame.crc + "|" + echo.length + "|" + children.length + "|" +
            firstChild.tagId + "|" + firstData[1] + "|" + secondChild.typeName + "|" + secondData[0];
        var vectorReply = recordsRx.recv();
        var graphReply = recordsRx.recv();
        var graphItems = graphReply.items;
        var graphAlias = graphReply.alias;
        var octet = recordsRx.recv();
        var word = recordsRx.recv();
        var exactBig = recordsRx.recv();
        var typedProof = answer + "|" + vectorReply[0] + "|" + vectorReply[1] + "|" +
            graphItems[0] + "|" + graphAlias[0] + "|" + original + "|" + octet + "|" + word + "|" + exactBig;
        var recordsAck = sync.send(typedProof);
        var recordWriterClosed = recordsTx.delete();
        var recordReaderClosed = recordsRx.delete();
        var ended = sync.delete();
    }
}
