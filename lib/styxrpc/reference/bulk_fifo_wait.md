# `styxrpc_bulk_fifo_wait`

[Русский](bulk_fifo_wait.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_wait(StyxRpcBulkFifo *end, int timeout_ms);
```

Linux hosted SDK, link `StyxRpc::launch`.

Call from the data worker after acceptance. `timeout_ms` is a nonnegative millisecond budget, or -1 to wait until readiness or cancellation. The direction comes from `end`. `STYXRPC_OK` means the data operation can run or its byte count is complete. Readiness can include EOF or transport error, so check the I/O result. `STYXRPC_MORE` means timeout, an interrupted wait or acceptance pending. `STYXRPC_INVALID` means bad arguments, local failure or cancellation. No control port or mutex is held during the wait.

[Local FIFO tutorial](../BULK_FIFO.md)
