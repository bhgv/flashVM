// Copyright (c) 2026 bhgv
// EN: Receive a Board, then check the same shape in a top-level array.
// RU: Принять Board, затем проверить ту же форму внутри корневого массива.
function onEnterFrame() {
    if (!nestedRecordDone) {
        var port = vfs.chan("/nested-record-rpc", 0, "legacy");
        var board = port.recv();
        var sent = port.send(_root.editBoard(board));
        var group = port.recv();
        var verified = port.send(group[1].label + "," + group[0].layout.rows[0].id + "," + group[1].layout.rows[0].tag);
        var closed = port.delete();
        nestedRecordDone = true;
    }
}
