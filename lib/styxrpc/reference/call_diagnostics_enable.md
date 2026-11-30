# styxrpc_call_diagnostics_enable

[Русский](call_diagnostics_enable.ru.md) · [Declaration](../include/styxrpc/diagnostics.h) · [Implementation](../src/call_diagnostics.c) · [Diagnostics guide](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>

int styxrpc_call_diagnostics_enable(const char *label);
```

Link the hosted `StyxRpc::launch` target. Call once at process startup
before invoking RPCs or starting any caller threads. Pass a
NUL-terminated label of 1–15 bytes using lowercase ASCII letters,
digits, underscores or hyphens. The library copies the label.
Success returns 1. An invalid label returns 0 and preserves the
current setting.

Timed scalar, managed, graph and channel invocations write one
`NATIVESTYXRPC_CALL` line to stderr from the calling thread upon
completion. Concurrent callers serialize whole lines. The duration
uses a local monotonic clock and includes request preparation, waits
for the peer, and reply validation. When the clock is unavailable
the invocation returns its ordinary outcome. Enabling the report
does not perform Styx I/O. Keep stderr writable and allow for
output from multiple threads.

```c
if (!styxrpc_call_diagnostics_enable("sdk"))
{
    return 1;
}
/* Start the RPC clients and collect stderr. */
```

[Reentrant C SDK example used by the tests](../tests/flashvm/reenter_sdk.c)
