# styxrpc_named_open_buffered_until

[Русский](named_open_buffered_until.ru.md) · [Declaration](../include/styxrpc/named_channel.h) · [Implementation](../src/named_channel_client.c) · [Wire contract](named_channel.md)

```c
#include "styxrpc/named_channel.h"

StyxRpcIoOutcome styxrpc_named_open_buffered_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state);
```

Link the hosted `StyxRpc::launch` target. The client uses a read/write
`/.channels` control fid to enroll one participant in an existing or new
named FIFO. Libstyxrpc's hosted provider and the paired DisVM provider
accept the same request.

| Parameter | Contract |
| --- | --- |
| `session` | Borrowed attached Styx client. Keep it alive through use of the port. |
| `path` | Borrowed canonical absolute VFS path, shorter than 1024 bytes including the initial slash. |
| `slots` | From 1 through `STYXRPC_NAMED_SLOTS` (8), counted in complete messages. All participants in a name specify the same capacity. |
| `out` | Writable pointer to the owned enrollment, set only on success. |
| `stop` | Optional callback on the calling thread. Return nonzero to stop enrollment. NULL gives the normal blocking wait. |
| `state` | Borrowed argument to `stop` through return. |

`STYXRPC_IO_OK` transfers one owned fid. `STYXRPC_IO_NOT_OPEN` covers
invalid local parameters or inability to open the service. A provider
can reject enrollment after open, for example on a capacity conflict or
a reserved path. Transport outcome and cancellation follow
[`styxrpc_named_open_until`](named_open_until.md). Failed calls preserve
`out` and retire temporary fids. The stop hook must leave that operation's
fid alone. The call can block on Styx control operations.

Use the returned participant with
[`styxrpc_named_send_until`](named_send_until.md) and
[`styxrpc_named_recv_until`](named_recv_until.md). Serialize each fid's
operations and close it with [`styxrpc_vfs_close`](vfs_close.md).
The last close releases unread frames, any registry cells they hold and
the exact name reservation.

```c
StyxRpcVfsFile *port = NULL;
if (styxrpc_named_open_buffered_until(session, "/jobs", 2, &port, NULL, NULL) == STYXRPC_IO_OK)
{
    /* Send or read frames here. The other participant also opens two slots. */
    styxrpc_vfs_close(port, 0);
}
```

[Complete C and DisVM exchange](../tests/flashvm/NAMED_BUFFER.md)
