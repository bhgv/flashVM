// Copyright (c) 2026 bhgv
// EN: Send a received Dis ADT through a different result lease while keeping its owner.
// RU: Передать принятый ADT Dis через другую аренду с сохранением владельца.
function proveRelayedFields(proxy) {
    var source = proxy.fields();
    var input = source[0];
    var unused = source[1];
    var item = input.recv();
    item.number = 15;
    item.text = "native";
    item.values = [1, 2];
    var ports = proxy.owned();
    var data = ports[0];
    var signal = ports[1];
    var sent = data.send(item);
    var again = data.recv();
    var confirmed = signal.recv();
    var evidence = sent + "|" + confirmed + "|" + item.number + "|" + item.text + "|" + item.values[0] + "|" + again.child.width + "|";
    item.number = 29;
    item.text = "confirmed";
    item.values[1] = 59;
    var returned = input.send(item);
    var ready = unused.send(1);
    var settled = unused.recv();
    var closedInput = input.close();
    var closedUnused = unused.close();
    var closedData = data.close();
    var closedSignal = signal.close();
    return evidence + settled + "|";
}
