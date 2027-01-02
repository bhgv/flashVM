# styxrpc_control_movie_notice

[Русский](control_movie_notice.ru.md) · [API](../include/styxrpc/control.h) · [Implementation](../src/control_events.inc)

```c
#include "styxrpc/control.h"
void styxrpc_control_movie_notice(StyxRpcControl *control);
```

Publish a coalesced scene revision for the supplied control tree. Call on
the playback owner after a meaningful capture or scene mutation, once
the event stream has been enabled and until producer shutdown.
Null/inactive control is ignored. The function returns no value and
does not inspect the guest, acquire a snapshot or advance the ordinary
debugger event cursor. With no open preview event fid, no wake is sent.
Subscribers get byte 1 and read the current scene through a separate fid.

[Check subscribers](control_movie_watched.md) · [Ordinary events](control_notice.md).
