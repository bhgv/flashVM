// Copyright (c) 2026 bhgv
// EN: Exercise cons, tuple and type expressions on the real FlashVM and DisVM.
// RU: Проверка ::, кортежей и выражений типов в настоящих FlashVM и DisVM.

Packet: adt {
    sequence: int;
    text: string;
    missing: string;
};


// EN: Send positional and named ADT values to a Dis channel and read the returned ADT.
// RU: Передать позиционное и именованное значение ADT в канал Dis и прочитать возвращённый ADT.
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
    var port = vfs.localChannel(limbo(Packet), 2);
    var sent = port.trySend(tuple);
    var owned = Packet(17, "native", nil);
    var second = port.trySend(Packet.toTuple(owned));
    var reply = proxy.carry(port);
    var closed = port.close();
    var record = Packet.fromTuple(reply);
    var fields = record.sequence + "|" + record.text + "|" + record.missing;
    var shape = limbo(list of (string, big));
    var text = mixedText + "|" + word + "|" + maximum + "|" + fields + "|" + shape + "|" + sent + "|" + second + "|";
    return !text.indexOf("1|word|2|end|9223372036854775806|9|other word|null|l[(sb)]|true|true|");
}
