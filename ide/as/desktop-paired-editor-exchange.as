// Copyright (c) 2026 bhgv
// EN: Run each named-channel source exchange on a short-lived real AS thread.
// RU: Выполнять каждый обмен исходником в отдельном системном потоке AS.


// EN: Send the counted request and each immutable source fragment, then collect
// the reply. A task owns its enrollment through completion and cancellation.
// RU: Отправить заголовок и неизменяемые части, затем собрать ответ.
// Участие в канале принадлежит задаче до её завершения или отмены.
asinc function exchangeDesktopSource(header, parts) {
    var port = vfs.chan("/ide-source");
    var sent = port.send(header);
    var index = 0;
    while (Math.max(0, parts.length - index)) {
        sent = port.send(parts[index]);
        index = index + 1;
    }
    var reply = port.recv();
    if (!reply.indexOf("k")) {
        var count = ("0x" + reply.substr(33, 8)) * 1;
        var source = [];
        while (Math.max(0, count - source.length)) {
            var added = source.push(port.recv());
        }
        reply = reply + source.join("");
    }
    var closed = port.delete();
    return reply;
}
