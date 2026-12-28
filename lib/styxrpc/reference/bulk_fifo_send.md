# `styxrpc_bulk_fifo_send`

[Русский](bulk_fifo_send.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_send(StyxRpcBulkFifo *sender,
    const void *bytes, size_t size, size_t *used);
```

Linux hosted SDK, link `StyxRpc::launch`.

Write an available prefix from the borrowed `bytes` buffer to the sender endpoint. `size` is its byte extent. The call never writes beyond the authorized count. On `STYXRPC_OK`, `used` is the number written. Zero accompanies an empty request or the declared end. On `STYXRPC_MORE`, wait for acceptance or writability. On `STYXRPC_INVALID`, the endpoint, buffer or transport is invalid or cancelled. Serialize writes in the producer. The UniBus owner may step concurrently. A successful write acknowledges local buffer admission. Final confirmation arrives through UniBus.

[Local FIFO tutorial](../BULK_FIFO.md)
