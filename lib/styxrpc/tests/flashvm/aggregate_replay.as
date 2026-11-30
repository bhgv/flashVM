// Copyright (c) 2026 bhgv
// EN: Replay inspected S-records while their originating Limbo cell handle is closed.
// RU: Пересылка просмотренных S-записей после закрытия исходной ячейки Limbo.


// EN: Replay the frame, the body, and an extracted child through a native byte queue.
// RU: Переслать полный кадр, тело и извлечённого потомка через байтовую очередь.
function replayCarrier(source) {
    var queue = vfs.localChannel("a[y]", 1);
    var frame = source.recv(channel.SRECORD);
    var sentFrame = queue.send(frame, channel.NOWAIT);
    var first = queue.recv();
    var body = source.recv(channel.SRECORD_DATA);
    var sentBody = queue.send(body, channel.NOWAIT);
    var second = queue.recv();
    var sequence = source.recv();
    var children = sequence.nested();
    var extracted = children[0].data();
    sequence = null;
    children = null;
    var child = vfs.srecord(extracted.tagId, extracted);
    extracted = null;
    var sentChild = queue.send(child, channel.NOWAIT);
    var third = queue.recv();
    var closed = queue.close();
    return first + "/" + second + "/" + third;
}
