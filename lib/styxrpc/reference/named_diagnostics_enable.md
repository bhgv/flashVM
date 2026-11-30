# named_diagnostics_enable

[Русский](named_diagnostics_enable.ru.md) · [StyxRPC](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_named_diagnostics_enable(StyxRpcNamedRegistry *registry);
```

Enable lifetime accounting for the named registry. Supply a live registry
before creating or using endpoints. Call while the registry is idle,
with exclusive bootstrap ownership. Return 1 on success, including a
repeated bootstrap call, and 0 for NULL. The function does not reset
counters, perform I/O or transfer ownership. Once enabled, accounting
continues until registry destruction. Timing may be unavailable on a
host without monotonic clocks.

`StyxRpc::serve`

[named_diagnostics_read](named_diagnostics_read.md) · [Header](../include/styxrpc/diagnostics.h#L68) · [Source](../src/named_diagnostics.inc#L48) · [Test](../tests/named_diagnostics.c)
