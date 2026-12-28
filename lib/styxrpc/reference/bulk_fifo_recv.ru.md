# `styxrpc_bulk_fifo_recv`

[English](bulk_fifo_recv.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_recv(StyxRpcBulkFifo *receiver,
    void *bytes, size_t size, size_t *used);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Читает доступный префикс в заимствованный буфер `bytes` длиной `size` байтов. При `STYXRPC_OK` в `used` записано число байтов. Ноль соответствует пустому запросу либо объявленному концу. После последнего байта обслужите управление для проверки EOF и завершения обмена. `STYXRPC_MORE` означает ожидание согласования либо данных. `STYXRPC_INVALID` включает преждевременный EOF, сбой, отмену и ошибку аргумента. Вызовы чтения выполняйте последовательно в потоке приёмника. Владелец UniBus может обслуживать порт параллельно.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
