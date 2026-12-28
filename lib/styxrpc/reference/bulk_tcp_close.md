# `styxrpc_bulk_tcp_close`

[Русский](bulk_tcp_close.ru.md) · [Source](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

void styxrpc_bulk_tcp_close(StyxRpcBulkTcp *end);
```

Linux C SDK. Link `StyxRpc::bulk_tcp`.

Consume the owned `end`. First retire its message callbacks and stop other calls with the same endpoint. `NULL` is harmless. The call requests cancellation if needed, joins the worker, clears the SDK copy of the key and releases resources. The join can wait for an application callback to return. Call from outside the worker and arrange for callbacks to finish independently.

[TCP stream setup](../BULK_TCP.md) · [Two-process fixture](../tests/bulk_tcp.c)
