# `styxrpc_bulk_fifo_close`

[Русский](bulk_fifo_close.ru.md)

```c
#include <styxrpc/bulk_fifo.h>

void styxrpc_bulk_fifo_close(StyxRpcBulkFifo *end);
```

Linux hosted SDK, link `StyxRpc::launch`.

Consume one owned endpoint. NULL is harmless. Before closing, retire its callback registration or close its UniBus port, and stop and join data workers that use it. When a control port disappears, close the corresponding endpoints as part of its cleanup. A live peer notices unfinished closure on its next control step or data operation.

[Local FIFO tutorial](../BULK_FIFO.md)
