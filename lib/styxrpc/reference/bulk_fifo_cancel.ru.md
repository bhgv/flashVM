# `styxrpc_bulk_fifo_cancel`

[English](bulk_fifo_cancel.md)

```c
#include <styxrpc/bulk_fifo.h>

void styxrpc_bulk_fifo_cancel(StyxRpcBulkFifo *end);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Отменяет незавершённый конец и пробуждает поток данных. Вызывайте из потока, который удерживает живой конец. NULL допустим. Продолжите обслуживание управления у владельца порта, чтобы отправить ABORT уже начатого обмена. При потере порта освободите конец через close. Успешный результат завершённого обмена сохраняется.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
