# styxrpc_server_pin_wake

[Русский](server_pin_wake.ru.md) · [Declaration](../include/styxrpc/serve.h) · [Implementation](../src/serve_program_wait.inc)

```c
#include <styxrpc/serve.h>

struct StyxPhyWake *styxrpc_server_pin_wake(StyxRpcServer *server);
```

Link `StyxRpc::serve`. Call on the owner of the borrowed server. The function returns an owned transport wake pin, or NULL if the server is absent or the transport cannot be pinned. A worker can signal the pin through [styxphywake](../../styx/server/phy/server.h) after publishing data or completion. The signal interrupts the owner's transport wait. Processing still takes place on the owner.

Keep the pin alive until every user has finished signaling. Release it with [styxphywakefree](../../styx/server/phy/server.h). The pin retains transport readiness state independently of the server dispatcher.

[Owner step](server_owner_step_for.md) · [FlashVM call and wake](../../../flashVM/src/styxrpc/wire_wait.c)
