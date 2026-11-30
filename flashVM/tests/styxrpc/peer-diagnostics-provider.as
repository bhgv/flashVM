// Copyright (c) 2026 bhgv
// EN: Write through the received reference and wait for its owner's disconnect.
// RU: Записать по полученной ссылке и дождаться отключения её владельца.


// EN: Echo the old slot value, then wait for the caller to disconnect.
// RU: Вернуть прежнее значение ячейки и дождаться отключения вызывающего.
function onEnterFrame() {
    if (!diagnosticsDone) {
        var port = vfs.chan("/paired-diagnostics");
        var bindings = [];
        bindings.alias = port.recv();
        var previous = bindings.alias;
        bindings.alias = 77;
        var sent = port.send(previous);
        var pending = port.recv();
        diagnosticsDone = true;
    }
}
