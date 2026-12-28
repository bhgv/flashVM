# `styxrpc_bulk_fifo_send`

[English](bulk_fifo_send.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_send(StyxRpcBulkFifo *sender,
    const void *bytes, size_t size, size_t *used);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Записывает доступный префикс заимствованного буфера `bytes` на конец отправителя. `size` задаёт размер буфера в байтах. Запись ограничена остатком разрешённой длины. При `STYXRPC_OK` в `used` записано число байтов. Ноль соответствует пустому запросу либо объявленному концу. При `STYXRPC_MORE` дождитесь приёма предложения или готовности записи. `STYXRPC_INVALID` означает ошибку аргумента, сбой либо отмену. Вызовы записи выполняйте последовательно в потоке отправителя. Владелец UniBus может обслуживать порт параллельно. Запись подтверждает приём байтов в местный буфер. Итоговое подтверждение приходит по UniBus.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
