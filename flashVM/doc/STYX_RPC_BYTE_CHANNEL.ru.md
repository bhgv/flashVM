# Байтовый канал парного RPC

[English](STYX_RPC_BYTE_CHANNEL.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

Создайте канал через `vfs.localChannel("a[y]", slots)` или получите его
из вызова нативного RPC. Сигнатура на стороне Limbo — `chan of array of byte`.
На стороне FlashVM используйте `send` и `recv` самого канала.

```actionscript
var request = vfs.localChannel("a[y]", 1);
request.send([ref model.total], channel.NOWAIT);
var reply = proxy.relay(request);
var value = reply.recv();
```

На проводе каждый элемент содержит одну [S-запись](UNIBUS_SRECORD.ru.md)
размером до 8192 байтов. Обычный приём восстанавливает тип. Ссылки
удерживаются реестром до открытия аренд получателем. Канал занимают
копии, циклические графы, ссылки на экспорты и именованные ячейки.

Вызов `close()` у локального канала FlashVM освобождает аренды
непрочитанных сообщений в очереди. Получатель может распаковать
сообщение, извлечённое до закрытия.
Двусторонняя очередь результата также освобождает непрочитанные жетоны
при отзыве последней аренды партнёра и fid операций. Получатель
может распаковать запись, которую уже успел принять.
[Колбэк очереди C](../../lib/styxrpc/reference/channel_mailbox_cleanup.ru.md)

Если `recv` вернул `SRecord` или `SRecordData` с живой ссылкой,
представление удерживает аренду исходной записи. Тело и вложенные
представления разделяют эту аренду. Их можно отправить повторно после
того, как первоначальный отправитель закрыл свою аренду. Сборщик мусора ставит закрытие
аренды в очередь, когда освобождает последнее связанное представление.

В Limbo импортируйте `RecordMessage` из загруженного Styxnamed и
вызывайте `send(value [, mode])` и `recv([mode])` на самом байтовом
канале. `recv()` выдаёт типизированный вариант. `RawRecords` и
`ByteRecords` выбирают полную запись и её тело. Для явной подготовки
или разбора сообщения доступны [pack](../../disVM/runtime/styx-named-api/pack.ru.md)
и [unpack](../../disVM/runtime/styx-named-api/unpack.ru.md).

[send](STYX_RPC_BYTE_CHANNEL_SEND.ru.md) · [recv](STYX_RPC_BYTE_CHANNEL_RECV.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
