# styxrpc_control_enable_events

[Русский](control_enable_events.ru.md) · [API](../include/styxrpc/control.h) · [Implementation](../src/control_events.inc)

```c
#include "styxrpc/control.h"

int styxrpc_control_enable_events(StyxRpcControl *control, StyxRpcServer *server);
```

Enable the optional read-only `.debug-events` entry (Qid 6) in a control
tree or module slot. Call once on the owner before serving fids or
starting notice producers. Returns 1 on success, 0 on invalid arguments,
duplicate activation or inability to retain the server's wake capability.
Each open gets an independent revision cursor and returns one initial
byte 1. Later reads wait for a new revision, without a periodic read
deadline. The owner serves pending fids before its next blocking wait.
Stop and join producers and retire open fids before destroying the control;
the control owns the retained wake capability.

[Publish a change](control_notice.md) · [Player protocol](../../../flashVM/doc/STYX_RPC_DEBUG.md#change-notifications)
