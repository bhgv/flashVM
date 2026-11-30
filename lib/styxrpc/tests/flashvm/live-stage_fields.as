// Copyright (c) 2026 bhgv
// EN: Use ordinary properties on a received Dis reference and echo its identity.
// RU: Обратиться к полям ссылки Dis и вернуть её идентичность обычным каналом.
function proveNativeFields(proxy) {
    var ports = proxy.fields();
    var data = ports[0];
    var signal = ports[1];
    var box = data.recv();
    var child = box.child;
    var before = box.number + "|" + box.text + "|" + child.width;
    child.width = 42;
    box.number = 29;
    box.text = "confirmed";
    box.values = [3, 59];
    var sent = data.send(box);
    var ready = signal.send(1);
    var confirmed = signal.recv();
    var closedData = data.close();
    var closedSignal = signal.close();
    var after = box.child;
    return before + "|" + confirmed + "|" + box.number + "|" + after.width + "|";
}
