// Copyright (c) 2026 bhgv
// EN: Access native scalars and variant data through the common StyxRPC transport.
// RU: Обратиться к нативным скалярам и данным вариантов через общий транспорт StyxRPC.


// EN: Attach, write and forward the fields. Limbo owns their publication.
// RU: Подключить, изменить и переслать поля. Публикацией владеет Limbo.
Bundle: adt { name: string; data: array of int; };
Caption: adt { id: int; pick { Text => text: string; Count => count: big; } };

function onEnterFrame() {
    if (!nativeFieldsOpened) {
        var port = vfs.chan("/native-fields"); // Use the same mounted named service.
        var fields = []; // Keep each received reference as a writable member binding.
        fields.hits = port.recv();
        fields.misses = port.recv();
        var rootAlias = port.recv(); // Bind the same field to a local name.
        var initial = port.send(fields.hits + "," + fields.misses);
        var changed = port.recv(); // Limbo has assigned directly to both original fields.
        var observed = fields.hits + "," + fields.misses;
        fields.hits = 0 - 2147483647 - 1; // Write the exact signed Int32 minimum.
        var result = rootAlias; // Read the live value after the write through fields.hits.
        rootAlias = 99; // Changes a local variable only.
        var forwardedHits = port.send(ref fields.hits); // Keep the original field reference.
        var forwardedMisses = port.send(ref fields.misses);
        var proof = port.send(observed + "," + result + "," + rootAlias);
        // Attach a named record to the original native string, big, array and child ADT.
        var nativeRecord = port.recv();
        var firstNative = port.send(nativeRecord.title + "," + nativeRecord.total + "," + nativeRecord.items[2] + "," +
            nativeRecord.child.hits + "," + nativeRecord.copied + "," + nativeRecord.items[0]);
        nativeFieldsOpened = true;
    }
    if (!nativeFieldsDone) {
        var ownerChanged = port.recv(); // Limbo has written all four native fields directly.
        var changedNative = port.send(nativeRecord.title + "," + nativeRecord.total + "," + nativeRecord.items[2] + "," + nativeRecord.child.hits);
        // Carry a native ref through a typed channel argument and returned channel.
        var relayFile = vfs.open("/ref-carrier.dis");
        var relay = relayFile.load();
        var relayFileClosed = relayFile.close();
        var outgoing = vfs.localChannel("a[y]", 1);
        var sending = vfs.refChannel(outgoing);
        var accepted = sending.send(ref nativeRecord.total, channel.NOWAIT);
        var incoming = relay.relay(outgoing);
        var replies = vfs.refChannel(incoming);
        var wire = [];
        wire.total = replies.recv();
        var exact = port.send(wire.total + "," + nativeRecord.total);
        // Native pick fields cross through the declared fixed tuple of one known case.
        var sourceCaption = Caption.Text(3, "relay");
        var caseTuple = Caption.Text.toTuple(sourceCaption);
        var caption = Caption.Text.fromTuple(relay.caption(caseTuple[0], caseTuple[1]));
        var caseProof = port.send(caption.tag + "," + caption.id + "," + caption.text + "," + limbo(Caption.Count));
        var unloadRelay = os.unload(relay);
        var closeIncoming = incoming.close();
        var closeOutgoing = outgoing.close();

        nativeRecord.title = "AS updated";
        nativeRecord.total = "-9223372036854775808"; // Decimal String preserves the entire signed range.
        nativeRecord.items[2] = 99; // Updates the captured array even though the original field was rebound.
        nativeRecord.child.hits = 70;
        var nativeProof = port.send(nativeRecord.title + "," + nativeRecord.total + "," + nativeRecord.items[2] + "," + nativeRecord.child.hits);
        var returnedNative = port.send(nativeRecord); // Forward the record, preserving its exact slot bindings.

        var local = 23; // Publish an ordinary AS slot inside an otherwise copied graph.
        var bundle = Bundle("shared", [ref local]);
        bundle.alias = bundle.data;
        bundle.loop = bundle;
        var nested = port.send(bundle);
        var copied = port.recv();
        copied.data[0] = 47;
        copied.loop.name = "cycle";
        var nestedProof = port.send(copied.alias[0] + "," + local + "," + copied.name + "," + copied.data.length + "," + bundle.name);

        var items = port.recv(); // This entire Array holds a revision-checked shared cell.
        var ordered = items.sort();
        var sorted = items.join(",");
        var length = items.push(7);
        var last = items.pop();
        var removed = items.splice(1, 2, 8);
        var removedText = removed.join(",");
        items.length = 2;
        var arrayProof = port.send(sorted + "|" + length + "|" + last + "|" + removedText + "|" +
            items.length + "|" + items.join(","));
        var deleted = delete items[0];
        var missing = delete items[0];
        var deleteProof = port.send(deleted + "," + missing + "," + items.length + "," + items.join(":"));
        var closed = port.delete(); // Retire only the channel participant.
        nativeFieldsDone = true;
    }
}
