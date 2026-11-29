// Copyright (c) 2026 bhgv
// EN: Check local aliases once, then wait for publication by the attached peer.
// RU: Один раз проверить локальные ссылки, затем дождаться публикации второй FlashVM.


// EN: Check write-through, forwarding and snapshots before the remote readiness exchange.
// RU: Проверить запись через ссылку, пересылку и снимки до обмена готовностью с партнёром.
function onEnterFrame() {
    if (!refChecked) {
        var counter = 41;
        var first = channel.create("ref", 2);
        var second = channel.create("ref", 2);
        var queued = first.send(ref counter);
        var bindings = []; // Keep the received ref in a writable field.
        bindings.alias = first.recv();
        bindings.alias = bindings.alias + 1;
        var snapshotQueued = second.send(bindings.alias);
        var referenceQueued = second.send(ref bindings.alias);
        var snapshot = second.recv();
        bindings.forwarded = second.recv();
        bindings.forwarded = bindings.forwarded + 3;
        Math.refTestCell = 15;
        var propertyQueued = first.send(ref Math.refTestCell);
        bindings.propertyAlias = first.recv();
        bindings.propertyAlias = bindings.propertyAlias + 2;
        var firstClosed = first.close();
        var secondClosed = second.close();
        bindings.alias = bindings.alias + 1;
        var values = counter + "," + bindings.alias + "," + snapshot + "," + bindings.forwarded + "," + bindings.propertyAlias + "," + Math.refTestCell;
        var sends = queued + "," + snapshotQueued + "," + referenceQueued + "," + propertyQueued;
        var proof = "[" + values + "|" + sends + "]";
        if (!proof.indexOf("[46,46,42,46,17,17|true,true,true,true]")) {
            refValuesMatch = true;
        }
        var literal = channel.create("ref", 1);
        var source = [1, 2, 3];
        var lent = literal.send(ref source, channel.NOWAIT);
        var view = literal.recv(channel.NOWAIT);
        view[2] = 99;
        view[8] = 77;
        view = [4, 5, 6]; // Drop only the received root binding.
        var rootProof = source[2] + "," + source[8] + "," + view[2];
        var anonymous = literal.send(ref [1, 2, 3]);
        var array = literal.recv();
        array[2] = 42;
        var text = ref "old";
        var mixed = [17, ref text];
        mixed[1] = "new"; // Write through the reference stored in this literal.
        var mixedProof = mixed[0] + "," + text;
        if (rootProof.indexOf("99,77,6")) {
            refValuesMatch = false;
        }
        if (mixedProof.indexOf("17,new")) {
            refValuesMatch = false;
        }
        if (array[2] - 42) {
            refValuesMatch = false;
        }
        if (!lent) {
            refValuesMatch = false;
        }
        if (!anonymous) {
            refValuesMatch = false;
        }
        var literalClosed = literal.close();
        // The following frames must not bind the same names again.
        // Следующие кадры не должны повторно привязывать эти имена.
        refChecked = true;
    }
    if (!refDone) {
        if (refValuesMatch) {
            if (!refSawMissing) {
                var missing = vfs.stat("/ref-ready");
                var missingStatus = missing.join(",");
                if (!missingStatus.indexOf("1,")) {
                    refSawMissing = true;
                }
            } else {
                if (!refRequested) {
                    var gate = vfs.stat("/ref-release");
                    var gateStatus = gate.join(",");
                    if (!gateStatus.indexOf("0,")) {
                        var released = vfs.exec("/ref-release");
                        refRequested = true;
                    }
                } else {
                    var ready = vfs.stat("/ref-ready");
                    var readyStatus = ready.join(",");
                    if (!readyStatus.indexOf("0,")) {
                        var reported = _root.reportPeerResult();
                        refDone = true;
                    }
                }
            }
        }
    }
}
