// Copyright (c) 2026 bhgv
// EN: Read two native publications in order and acknowledge each last access.
// RU: Прочитать две нативные публикации по очереди и подтвердить последнее обращение к каждой.
function onEnterFrame() {
    if (!pickRecordDone) {
        var port = vfs.chan("/pick-record-rpc", 0, "legacy");
        var original = port.recv();
        var firstProof = port.send(_root.inspectChoice(original));
        var rows = port.recv();
        var done = port.send(_root.editChoices(rows));
        var closed = port.delete();
        pickRecordDone = true;
    }
}
