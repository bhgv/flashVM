# styxrpc_control_movie_watched

[Русский](control_movie_watched.ru.md) · [API](../include/styxrpc/control.h) · [Implementation](../src/control_events.inc)

```c
#include "styxrpc/control.h"
int styxrpc_control_movie_watched(const StyxRpcControl *control);
```

Return nonzero if the live control tree has any open movie-event reader,
zero otherwise, including a null control. The count is atomic; the result
is advisory, not a reservation. Producers can avoid optional extra scene
captures when no one is viewing. Never use the query as proof that a
particular fid is alive or that a byte has been delivered.
[Publish](control_movie_notice.md).
