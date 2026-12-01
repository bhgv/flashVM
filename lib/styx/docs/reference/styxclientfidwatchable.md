# styxclientfidwatchable

[Русская версия](styxclientfidwatchable.ru.md) · [Declaration](../../client/client.h) · [Implementation](../../client/fid.c)

```c
#include <styx/client/client.h>

int styxclientfidwatchable(StyxFid *fid);
```

Reports whether a borrowed, pinned fid belongs to a live native multiplexed
session with at least two request slots. Returns one when the session supports
long-lived reads. Returns zero for null, serial, single-slot or terminal
sessions. Admission still depends on current slot availability.

The query performs no I/O and retains no references. Keep the fid pinned for
the call. [Long-lived reads](styxclientreadwatch.md)
