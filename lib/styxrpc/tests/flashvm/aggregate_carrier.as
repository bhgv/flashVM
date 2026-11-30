// Copyright (c) 2026 bhgv
// EN: Exercise explicit retirement of unread references in a local byte queue.
// RU: Проверить явное освобождение непрочитанных ссылок в локальной байтовой очереди.


// EN: Queue a reference to a fresh local slot, close unread, and return send success.
// RU: Поставить ссылку на новую ячейку в очередь, закрыть её и вернуть результат отправки.
function closeUnreadQueue() {
    var value = "sample";
    var queue = vfs.localChannel("a[y]", 1);
    var sent = queue.send(ref value, channel.NOWAIT);
    var closed = queue.close();
    return sent;
}
