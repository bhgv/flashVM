# `styxrpc_bulk_fifo_recv`

[Русский](bulk_fifo_recv.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_recv(StyxRpcBulkFifo *receiver,
    void *bytes, size_t size, size_t *used);
```

Linux hosted SDK, link `StyxRpc::launch`.

Read an available prefix into the borrowed `bytes` buffer of `size` bytes. On `STYXRPC_OK`, `used` reports byte progress. Zero accompanies an empty request or the declared end. Run a control step after the last byte to verify EOF and complete the exchange. `STYXRPC_MORE` means acceptance or data is pending. `STYXRPC_INVALID` includes premature EOF, failure, cancellation and invalid arguments. Serialize reads in the consumer. The UniBus owner may step concurrently.

[Local FIFO tutorial](../BULK_FIFO.md)
