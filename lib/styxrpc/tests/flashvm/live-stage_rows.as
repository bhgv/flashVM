// Copyright (c) 2026 bhgv
// EN: Change a whole tuple in a captured native array through ordinary indexing.
// RU: Изменить целый кортеж исходного нативного массива обычной индексацией.
function proveTupleArray(proxy) {
    var ports = proxy.rows();
    var data = ports[0];
    var signal = ports[1];
    var box = data.recv();
    var items = box.items;
    var old = items[1];
    items[1] = [21, 34];
    var sent = signal.send(1);
    var confirmed = signal.recv();
    var closedData = data.close();
    var closedSignal = signal.close();
    var after = items[1];
    var evidence = old[0] + "|" + old[1] + "|" + after[0] + "|" + after[1] + "|" + confirmed;
    return !evidence.indexOf("3|5|21|34|1");
}
