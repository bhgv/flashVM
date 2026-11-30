// Copyright (c) 2026 bhgv
// EN: Send an original Flash ADT through the ordinary typed channel.
// RU: Передать оригинальный ADT Flash через обычный типизированный канал.
function proveOwnedFields(proxy) {
    var ports = proxy.owned();
    var data = ports[0];
    var signal = ports[1];
    var item = [];
    var child = [];
    item.number = 15;
    item.text = "native";
    child.width = 19;
    item.child = child;
    item.values = [1, 2];
    var sent = data.send(item);
    var again = data.recv();
    var confirmed = signal.recv();
    var closedData = data.close();
    var closedSignal = signal.close();
    again.number = again.number + 1;
    return sent + "|" + confirmed + "|" + item.number + "|" + item.text + "|" + item.values[0] + "|" + item.child.width + "|";
}
