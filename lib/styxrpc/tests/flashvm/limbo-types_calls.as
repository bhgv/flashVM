// Copyright (c) 2026 bhgv
// EN: Exercise cons, tuple and type expressions on the real FlashVM and DisVM.
// RU: Проверка ::, кортежей и выражений типов в настоящих FlashVM и DisVM.

Packet: adt {
    sequence: int;
    text: string;
    missing: string;
};

// EN: All eight direct fields fit the lowered AVM1 argument lists.
// RU: Все восемь полей помещаются в списки аргументов AVM1.
Eight: adt {
    a: int;
    b: int;
    c: int;
    d: int;
    e: int;
    f: int;
    g: int;
    h: int;
};

// EN: Exercise dense literals, value copies, named RPC and a native channel lease.
// RU: Проверить плотные литералы, копии, именованные RPC и аренду нативного канала.
function proveTypes(proxy) {
    var mixed = 1::"word"::2;
    var mixedText = mixed.join("|");
    var tail = nil;
    var list = ("☀", "-9223372036854775808")::("end", "9223372036854775807")::tail;
    var result = proxy.words(list);
    var head = result[0];
    var word = head[0];
    var maximum = head[1];
    var tuple = (8, "other word", nil);
    var port = Packet.channel(2);
    var owned = Packet(17, "native", nil);
    // EN: Changing the source tests that the FIFO keeps the original copy.
    // RU: Изменение исходника проверяет, что очередь хранит прежнюю копию.
    var sent = port.send(owned, channel.NOWAIT);
    owned.sequence = 71;
    var copied = port.recv(channel.NOWAIT);
    var admitted = port.send(tuple, channel.NOWAIT);
    var second = port.send(copied, channel.NOWAIT);
    var reply = proxy.carry(port);
    var closed = port.close();
    var fields = reply.sequence + "|" + reply.text + "|" + reply.missing;
    // EN: The second Limbo module imports Packet from the first compiled module.
    // RU: Второй модуль Limbo импортирует Packet из первого скомпилированного модуля.
    var file = vfs.open("/packet-values.dis");
    var packets = file.load();
    var fileClosed = file.close();
    var pair = packets.packets([reply, owned]);
    var first = pair[0];
    var restored = Packet.fromTuple(pair[1]);
    var sink = packets.packetport(restored);
    // EN: The lease owns its method map independently of the loaded proxy.
    // RU: Аренда удерживает карту полей независимо от загруженного прокси.
    var unloaded = os.unload(packets);
    var nativePacket = sink.recv();
    var selection = sink.trySelect([[sink, copied]]);
    var picked = sink.trySelect([[sink]]);
    var returned = picked[1];
    var retired = sink.close();
    var empty = [];
    var widest = Eight(1, 2, 3, 4, 5, 6, 7, 8);
    var shape = limbo(list of (string, big));
    var text = mixedText + "|" + word + "|" + maximum + "|" + fields + "|" + shape + "|";
    var transfer = first.sequence + "|" + restored.text + "|" + nativePacket.sequence + "|" + returned.sequence + "|";
    var status = empty.length + "|" + widest.h + "|" + sent + "|" + admitted + "|" + second + "|" + unloaded + "|";
    return !(text + transfer + status).indexOf(
        "1|word|2|end|9223372036854775806|9|other word|null|l[(sb)]|71|other word|10|17|0|8|true|true|true|true|");
}
