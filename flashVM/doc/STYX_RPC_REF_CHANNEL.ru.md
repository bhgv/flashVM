# vfs.refChannel

[English](STYX_RPC_REF_CHANNEL.md) · [Реализация](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
var refs = vfs.refChannel(carrier [, "legacy"]);
```

Создаёт обёртку для открытого типизированного `chan of array of byte` в парной сессии. Получите `carrier` из нативного RPC или создайте его через `vfs.localChannel("a[y]", slots)`. В метод, ожидающий типизированный канал, передавайте сам `carrier`.

Возвращаемый Object имеет [send](STYX_RPC_REF_CHANNEL_SEND.ru.md) и [recv](STYX_RPC_REF_CHANNEL_RECV.ru.md). По умолчанию канал передаёт [единые S-записи](UNIBUS_SRECORD.ru.md#байтовый-носитель-и-штатный-обмен) размером до 8192 байтов. Поддерживаются копии значений, циклические графы, ссылки на опубликованные экспорты и именованные ячейки. Для именованных ячеек реестр удерживает аренды через одноразовый жетон. Точные экспорты должны оставаться опубликованными, пока их могут использовать получатели. Режим `"legacy"` подключает старый формат кадров. В Limbo ему соответствуют `packlegacy` и `unpacklegacy`.

Создание обёртки не обращается к транспорту. Недоступная пара, закрытый канал, неверное число аргументов или тип элементов вызывают ошибку. Обёртка удерживает объект канала. Завершите работу через закрытие исходного канала.

```actionscript
var carrier = vfs.localChannel("a[y]", 1);
var refs = vfs.refChannel(carrier);
var sent = refs.send([ref model.total], channel.NOWAIT);
var reply = proxy.relay(carrier);
```

На стороне Limbo кадры читаются и записываются через [Styxnamed.unpack](../../disVM/runtime/styx-named-api/unpack.ru.md) и [Styxnamed.pack](../../disVM/runtime/styx-named-api/pack.ru.md). См. [пример типизированной передачи и нативных групп](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md).

Для копии параметра или результата RPC без канала используйте [vfs.packVal](STYX_RPC_PACK_VAL.ru.md) или [vfs.unpackVal](STYX_RPC_UNPACK_VAL.ru.md) с `array of byte`.

Буфер, который удерживает аренды ячеек именованного реестра, доступен через [`vfs.chan(path, slots)`](STYX_RPC_NAMED_CHANNEL.ru.md).
