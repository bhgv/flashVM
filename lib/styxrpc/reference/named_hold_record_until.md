# styxrpc_named_hold_record_until

[Русский](named_hold_record_until.ru.md) · [Declaration](../include/styxrpc/named_srecord.h) · [Implementation](../src/named_channel_client.c) · [Named channels](named_channel.md)

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_named_hold_record_until(struct StyxClient *session,
    const void *frame, size_t size, StyxRpcVfsFile **lease,
    StyxRpcNamedStop stop, void *state);
```

Link `StyxRpc::launch`. Use an attached `session` that serves `/.channels`.
Pass the complete checked S-record in `frame` and its byte count, including
the header, in `size`. The UniBus `L` limit is 16 MiB. Open the independent lease while the
receive fid or another owner still holds the referenced cells. The server
pins registry cells inside the record and its declared children.

`STYXRPC_IO_OK` writes an owned fid into `lease`. Keep it open while an
inspection view or a forwarded record still depends on those cells.
Release it with `styxrpc_vfs_close(*lease, 0)`. Required module export
leases remain subject to the issuer’s lifetime.

Failure and cancellation leave `lease` unchanged and retire the temporary
fid. The provider rejects malformed records or stale cells. Calls can wait
for Styx I/O. The optional `stop(state)` runs on the calling thread and
returns nonzero on cancellation. NULL uses the blocking path. Keep `state`
alive until return. The stop hook must avoid reentering the session.

```c
StyxRpcVfsFile *hold = NULL;
if (styxrpc_named_hold_record_until(session, wire, length, &hold, NULL, NULL) == STYXRPC_IO_OK)
{
    styxrpc_vfs_close(reader, 0);
    /* The complete record can now be forwarded. */
    styxrpc_vfs_close(hold, 0);
}
```

[Runnable C and Limbo example](../tests/flashvm/named_buffer_sdk.c)
