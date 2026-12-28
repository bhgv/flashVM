# `styxrpc_message_lanes_send`

[English](message_lanes_send.md)

```c
#include <styxrpc/message_lanes.h>

StyxRpcStatus styxrpc_message_lanes_send(StyxRpcMessageLanes *lanes, uint32_t tag,
    const void *bytes, size_t size, uint64_t now_ms);
```

C SDK для Linux. Подключите `StyxRpc::message_lanes`.

Копирует `size` байтов из `bytes` в очередь разрешённого тега `tag` контроллера `lanes`. Для пустой записи допускается `NULL`. Передайте монотонное время `now_ms` в миллисекундах от тех же часов, что у `step`. Вызов выполняет владелец порта, в том числе из колбэка приёма.

Максимальный размер тела до обрамления составляет `STYXRPC_MESSAGE_LANES_PAYLOAD_MAX` байтов.

`OK` означает, что SDK сохранил запись и присвоил номер. `MORE` означает занятый бюджет исходящей очереди. Повторите вызов с теми же данными позже. `INVALID` обозначает ошибку аргументов, превышение границ записи, сбой выделения или окончательный сбой контроллера. При ошибке или ожидании вход сохраняется и порядковый номер не расходуется.

[Настройка каналов](../MESSAGE_LANES.ru.md) · [Пример с двумя процессами](../tests/message_lanes.c) · [Исходник](../src/message_lanes.c)
