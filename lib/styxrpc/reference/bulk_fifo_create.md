# `styxrpc_bulk_fifo_create`

[Русский](bulk_fifo_create.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

int styxrpc_bulk_fifo_create(uint64_t id, uint64_t length,
    StyxRpcBulkFifo **sender, StyxRpcBulkFifo **receiver);
```

Linux hosted SDK, link `StyxRpc::launch`.

Authorize one local stream. Both owners must belong to the same process. Use a nonzero `id` unique on their control session and the exact `length` in bytes, including zero. Pass distinct output pointers. The call returns 1 and two owned endpoints on success. A zero result leaves the outputs intact. It allocates the control state. The first accepted offer triggers creation of the socket pair.

[Local FIFO tutorial](../BULK_FIFO.md)
