# server_diagnostics_read

[Русский](server_diagnostics_read.ru.md) · [StyxRPC](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_server_diagnostics_read(StyxRpcServer *server, StyxRpcServerDiagnostics *out);
```

Fill caller-owned `out` with the enabled server's current reply queue
gauges and lifetime timings on the owner thread between turns or inside
an owner callback. Return 1 on success or 0 with `out` unchanged for a
NULL argument or disabled profiling. The snapshot includes completed
measurement intervals and does not await transport or deferred workers.
Duration fields use nanoseconds.

`StyxRpc::serve`

[server_diagnostics_enable](server_diagnostics_enable.md) · [Header](../include/styxrpc/diagnostics.h#L91) · [Source](../src/serve_diagnostics.inc#L38) · [Test](../tests/flashvm/named_buffer_sdk.c)
