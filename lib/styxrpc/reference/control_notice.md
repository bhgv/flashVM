# styxrpc_control_notice

[Русский](control_notice.ru.md) · [API](../include/styxrpc/control.h) · [Implementation](../src/control_events.inc)

```c
#include "styxrpc/control.h"

void styxrpc_control_notice(StyxRpcControl *control);
```

Publish an atomic revision and wake the owner of the deferred read fids.
Calls are allowed from native workers after successful
[activation](control_enable_events.md) and until producer shutdown.
The function does not inspect the guest or create a snapshot. A null or
inactive control is ignored. Several changes can coalesce into one byte
per reader; the reader must obtain current state from a separate fid.
Do not publish simply to indicate passage of time or a read-only query.
