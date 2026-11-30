// Copyright (c) 2026 bhgv
// EN: Publish one byte mailbox holding a reference ticket in its outgoing slot.
// RU: Опубликовать байтовую очередь с жетоном ссылки в исходящем слоте.


// EN: Return the prepared mailbox and keep the owner endpoint alive for polling.
// RU: Вернуть готовую очередь и сохранить конец владельца для опроса.
function retained(seed) {
    carrierPort = vfs.resultChannel("a[y]", 1);
    var value = seed;
    var sent = carrierPort.send(ref value, channel.NOWAIT);
    return carrierPort;
}
