# named_diagnostics_read

[Русский](named_diagnostics_read.ru.md) · [StyxRPC](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_named_diagnostics_read(StyxRpcNamedRegistry *registry, StyxRpcNamedDiagnostics *out);
```

Copy a coherent snapshot of a live, enabled registry into caller-owned
`out`. Return 1 on success or 0 with `out` unchanged for either NULL
argument or a disabled registry. The call acquires the name lock and
the operation lock in that order. The registry must stay alive for the
entire call. Do not call from a registry claim, visibility or drop hook.
The snapshot owns no leases and retains no native or VM pointers.
Duration fields use nanoseconds.

`StyxRpc::serve`

[named_diagnostics_enable](named_diagnostics_enable.md) · [Header](../include/styxrpc/diagnostics.h#L77) · [Source](../src/named_diagnostics.inc#L60) · [Test](../tests/named_diagnostics.c)
