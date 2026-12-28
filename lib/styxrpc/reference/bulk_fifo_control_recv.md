# `styxrpc_bulk_fifo_control_recv`

[Русский](bulk_fifo_control_recv.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

int styxrpc_bulk_fifo_control_recv(struct StyxRpcMessagePort *port,
    void *context, const void *payload, size_t size);
```

Linux hosted SDK, link `StyxRpc::launch`.

Register as the receiver for the bulk control v1 message type, or call from a dispatcher after looking up its transfer ID. `context` is the borrowed local endpoint. The payload is borrowed for `size` bytes during the call. Use the same port on its owner thread. Returns 1 for an accepted record and 0 for invalid framing, identity, port or control order. A valid cancellation retires the endpoint and permits other exchanges on the port to continue.

[Local FIFO tutorial](../BULK_FIFO.md)
