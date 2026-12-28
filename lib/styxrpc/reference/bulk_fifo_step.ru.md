# `styxrpc_bulk_fifo_step`

[English](bulk_fifo_step.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_step(StyxRpcBulkFifo *end,
    struct StyxRpcMessagePort *port);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Вызывайте на владельце заимствованного порта UniBus `port`, где зарегистрирован bulk control v1. Первый вызов отправителя ставит приглашение в очередь. Последующие вызовы продвигают обмен после передачи байтов, получения записи либо освобождения очереди. Для `end` передавайте один и тот же порт. Функция ставит записи в очередь без сетевого ввода-вывода. Результат `STYXRPC_MORE` означает активный обмен, `STYXRPC_OK` завершение, `STYXRPC_INVALID` сбой, отмену или неверный аргумент. У приёмника завершение наступает после постановки DONE в очередь, у отправителя после получения DONE.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
