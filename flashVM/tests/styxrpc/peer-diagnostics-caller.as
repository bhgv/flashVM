// Copyright (c) 2026 bhgv
// EN: Check a live slot round trip through the forward peer's named registry.
// RU: Проверить изменение живой ячейки через именованный реестр прямого пира.


// EN: Report only after the peer writes through our live slot.
// RU: Сообщить об успехе после записи пира в нашу живую ячейку.
function onEnterFrame() {
    if (!diagnosticsDone) {
        var port = vfs.chan("/paired-diagnostics");
        var source = 41;
        var sent = port.send(ref source);
        var reply = port.recv();
        var proof = "[" + source + "," + reply + "]";
        if (!proof.indexOf("[77,41]")) {
            var reported = _root.reportPeerResult();
            diagnosticsDone = true;
        }
    }
}
