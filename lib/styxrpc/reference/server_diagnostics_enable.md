# server_diagnostics_enable

[Русский](server_diagnostics_enable.ru.md) · [StyxRPC](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_server_diagnostics_enable(StyxRpcServer *server);
```

Enable transport profiling for the borrowed host server on its owner.
Call before the first dispatch step. Return 1 on success or 0 when
`server` is NULL or dispatch has begun. The call does no network I/O,
does not change a wire profile and transfers no ownership. The setting
lasts through server destruction.

`StyxRpc::serve`

[server_diagnostics_read](server_diagnostics_read.md) · [Header](../include/styxrpc/diagnostics.h#L84) · [Source](../src/serve_diagnostics.inc#L26) · [Test](../tests/flashvm/named_buffer_sdk.c)
