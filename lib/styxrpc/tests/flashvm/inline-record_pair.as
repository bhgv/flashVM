// Copyright (c) 2026 bhgv
// EN: Write the original inline records and read the result via a second publication.
// RU: Записать исходные встроенные поля и прочитать результат через вторую публикацию.
function onEnterFrame() {
    if (!inlineRecordDone) {
        var port = vfs.chan("/inline-record-rpc", 0, "legacy");
        var board = port.recv();
        var snapshot = port.recv();
        var before = board.rows[0].label;
        board.rows[0].label = "first";
        board.rows[0].metrics[0].amount = "9007199254740993";
        // Both views see the writes to the same original Limbo buffer.
        var proof = port.send(board.rows.length + "," + board.empty.length + "," + before + "," +
            snapshot[0].label + "," + snapshot[1].label + "," + snapshot[0].metrics[0].amount);
        var closed = port.delete();
        inlineRecordDone = true;
    }
}
