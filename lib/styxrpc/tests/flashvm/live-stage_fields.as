// Copyright (c) 2026 bhgv
// EN: Use ordinary properties on a received Dis reference and echo its identity.
// RU: Обратиться к полям ссылки Dis и вернуть её идентичность обычным каналом.
function proveNativeFields() {
    var ports = vfs.call("/stage-library.dis", "fields");
    var data = ports[0];
    var signal = ports[1];
    var box = data.recv();
    var child = box.child;
    var before = box.number + "|" + box.text + "|" + child.width;
    child.width = 42;
    box.number = 29;
    box.text = "confirmed";
    box.values[1] = 59;
    var held = box.values;
    var initial = held.length + "|" + held[0] + "|" + held[1];
    box.values = [3, 11];
    var current = box.values;
    current[1] = 59;
    var changed = box.values[1] + "|" + held[1];
    held[1] = 61;
    var replaced = current[1] + "|" + held[1];
    var sent = data.send(box);
    var ready = signal.send(1);
    var confirmed = signal.recv();
    var closedData = data.close();
    var closedSignal = signal.close();
    var after = box.child;
    return before + "|" + confirmed + "|" + box.number + "|" + after.width + "|" + initial + "|" + changed + "|" + replaced + "|" + current[1] + "|";
}
