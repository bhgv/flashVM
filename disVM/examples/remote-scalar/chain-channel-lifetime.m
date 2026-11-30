# Copyright (c) 2026 bhgv
# EN: Remote mixed selections and channels whose origin owns them across calls.
# RU: Удалённый смешанный выбор и каналы, которыми источник владеет между вызовами.
Chainchannellifetime: module {
    Counter: adt {
        number: int;
    };
    Box: adt {
        number: int;
        child: ref Counter;
        values: array of int;
        children: array of ref Counter;
        octets: array of byte;
    };
    mixed: fn(mode: int, remote, entered: chan of int): (int, int);
    buffered: fn(value: int): (chan of int, chan of int);
    relay: fn(port: chan of int, value: int): (int, chan of int);
    relayput: fn(port: chan of int, value: int);
    nested: fn(): (chan of (chan of int, chan of int), chan of int);
    relaypair: fn(port: chan of int): int;
    grantworker: fn(): (chan of (chan of int, chan of int), chan of int);
    waitvalue: fn(port, entered: chan of int): int;
    worker: fn(start: int): (chan of int, chan of int);
    openbox: fn(start: int): chan of ref Box;
};
