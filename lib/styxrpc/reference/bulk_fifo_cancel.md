# `styxrpc_bulk_fifo_cancel`

[Русский](bulk_fifo_cancel.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

void styxrpc_bulk_fifo_cancel(StyxRpcBulkFifo *end);
```

Linux hosted SDK, link `StyxRpc::launch`.

Cancel an unfinished endpoint and wake its data worker. Call from any owner that retains a live reference. NULL is harmless. Continue control steps on the port owner so an exchange already offered sends ABORT. If the port has gone away, retire the endpoint with close. A completed exchange retains its successful result.

[Local FIFO tutorial](../BULK_FIFO.md)
