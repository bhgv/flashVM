# styxrpc_server_owner_step_for

[Русский](server_owner_step_for.ru.md) · [Declaration](../include/styxrpc/serve.h) · [Implementation](../src/serve_program_wait.inc)

```c
#include <styxrpc/serve.h>

int styxrpc_server_owner_step_for(StyxRpcServer *server, int timeout_ms);
```

Link `StyxRpc::serve`. Advance a borrowed module-slot server configured with a native program tree. Call on the owner, outside the parser, while a native thread handles an outbound call. The nonnegative `timeout_ms` bounds the transport wait in milliseconds. Zero checks readiness immediately. Pass -1 to wait for transport activity or a signal through a [wake pin](server_pin_wake.md). The callback itself can take additional time.

The step accepts the native program subtree and staged application file reads and writes. It keeps callback arguments and the exact deferred request until completion or flush. Current bounds are 16 deferred I/O requests and eight active callback levels per server. Other application routes are unavailable during this restricted step. Keep the server and callback state alive across nested frames. A flushed request can lose its acknowledgement even after callback code ran.

Returns 1 while the server remains usable. Returns 0 for invalid arguments, a call from inside the parser, an incompatible server configuration or transport failure.

```c
while (!job_finished() && styxrpc_server_owner_step_for(reverse, -1))
{
    /* The worker publishes completion before signaling the wake pin. */
}
```

[Paired reentrant example](../tests/flashvm/REENTER.md)
