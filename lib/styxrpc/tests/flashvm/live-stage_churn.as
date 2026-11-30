// Copyright (c) 2026 bhgv
// EN: Reuse reverse program slots through one movie and one open channel.
// RU: Повторно использовать слоты программ в одном фильме и открытом канале.
function proveReleasedFields(proxy) {
    var ports = proxy.churn(64);
    var data = ports[0];
    var signal = ports[1];
    var proof = 0;
    var i = 0;
    while (64 - i) {
        var item = [];
        item.number = i;
        item.text = "turn";
        item.child = null;
        item.values = null;
        var sent = data.send(item);
        var received = signal.recv();
        proof = proof + (received - i) * (received - i);
        i = i + 1;
    }
    var closedData = data.close();
    var closedSignal = signal.close();
    return !proof;
}
