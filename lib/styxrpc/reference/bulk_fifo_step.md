# `styxrpc_bulk_fifo_step`

[Русский](bulk_fifo_step.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

StyxRpcStatus styxrpc_bulk_fifo_step(StyxRpcBulkFifo *end,
    struct StyxRpcMessagePort *port);
```

Linux hosted SDK, link `StyxRpc::launch`.

Call on the owner of the borrowed UniBus `port` registered for bulk control v1. The first sender step offers the stream. Subsequent steps advance pending control after byte progress, new input or output queue availability. Always pass the same port for `end`. The call queues records without network I/O. It returns `STYXRPC_MORE` while active, `STYXRPC_OK` after completion, or `STYXRPC_INVALID` on local failure, cancellation or invalid parameters. The receiver reports completion after queuing DONE. The sender reports completion after receiving DONE.

[Local FIFO tutorial](../BULK_FIFO.md)
