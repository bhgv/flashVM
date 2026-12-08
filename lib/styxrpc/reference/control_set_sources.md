# styxrpc_control_set_sources

[Русский](control_set_sources.ru.md) · [API](../include/styxrpc/control.h) · [Implementation](../src/control.c)

```c
#include "styxrpc/control.h"

void styxrpc_control_set_sources(StyxRpcControl *control,
    int (*snapshot)(void *context, unsigned char **bytes, size_t *size));
```

Add the read-only `.debug-sources` file to a control or module-slot server.
Call on the owner before serving fids. The callback uses the borrowed control
context from [styxrpc_control_create](control_create.md). It sets `*bytes` to
a `malloc`-owned snapshot and `*size` to its length in bytes. Return 1 to
transfer ownership to the read fid. On rejection leave the outputs empty
and release any temporary allocation. The wire sees only the bytes.

The first successful read freezes the snapshot for that fid. Later reads use
their byte offsets into it. Closing the fid releases the allocation. Pass a
NULL callback before starting the server to omit the file. The application
defines the format and must keep the callback safe during
[control-only dispatch](server_step_control.md).

[Movie snapshots](control_set_movie.md)
