// Copyright (c) 2026 bhgv
// EN: Replay inspected S-records while their originating Limbo cell handle is closed.
// RU: Пересылка просмотренных S-записей после закрытия исходной ячейки Limbo.


// EN: Replay the frame, the body, and an extracted child through a native byte queue.
// RU: Переслать полный кадр, тело и извлечённого потомка через байтовую очередь.
function replayCarrier(source) {
    var queue = vfs.chan(1, "a[y]", 1);
    var frame = source.recv(Channel.SRECORD);
    var sentFrame = queue.send(frame, Channel.NOWAIT);
    var first = queue.recv();
    var body = source.recv(Channel.SRECORD_DATA);
    var sentBody = queue.send(body, Channel.NOWAIT);
    var second = queue.recv();
    var sequence = source.recv();
    var children = sequence.nested();
    var extracted = children[0].data();
    sequence = null;
    children = null;
    var child = vfs.srecord(extracted.tagId, extracted);
    extracted = null;
    var sentChild = queue.send(child, Channel.NOWAIT);
    var third = queue.recv();
    var closed = queue.close();
    return first + "/" + second + "/" + third;
}
