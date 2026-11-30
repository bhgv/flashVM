// Copyright (c) 2026 bhgv
// EN: Send one Table by value and verify the exact access policy on both replies.
// RU: Отправить Table по значению и проверить точную политику обоих ответов.
function onEnterFrame() {
    if (!tableAccessDone) {
        var port = vfs.chan("/table-access-rpc", 0, "legacy");
        var sent = port.send(_root.sourceTable());
        var reply = port.recv();
        var native = port.recv();
        var proof = port.send(_root.readTable(reply, native));
        var done = port.delete();
        tableAccessDone = true;
    }
}
