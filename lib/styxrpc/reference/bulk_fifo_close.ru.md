# `styxrpc_bulk_fifo_close`

[English](bulk_fifo_close.md)

```c
#include <styxrpc/bulk_fifo.h>

void styxrpc_bulk_fifo_close(StyxRpcBulkFifo *end);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Освобождает один собственный конец. NULL допустим. Перед закрытием снимите регистрацию колбэка либо закройте его порт UniBus и дождитесь потоков данных, использующих этот конец. При потере порта закройте его концы при уборке ресурсов. Живая пара обнаружит незавершённое закрытие при следующем шаге управления либо операции с данными.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
