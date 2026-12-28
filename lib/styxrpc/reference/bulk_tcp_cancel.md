# `styxrpc_bulk_tcp_cancel`

[Русский](bulk_tcp_cancel.ru.md) · [Source](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

void styxrpc_bulk_tcp_cancel(StyxRpcBulkTcp *end);
```

Linux C SDK. Link `StyxRpc::bulk_tcp`.

Request cancellation of `end` and wake a worker waiting for socket I/O. Call from any thread while the endpoint is still owned. `NULL` and repeated calls are harmless. The worker finishes any running application callback independently. Cancellation applies to active or pending exchanges. On the port owner call [step](bulk_tcp_step.md) to queue ABORT for an exchange that has already started.

[TCP stream setup](../BULK_TCP.md) · [Two-process fixture](../tests/bulk_tcp.c)
