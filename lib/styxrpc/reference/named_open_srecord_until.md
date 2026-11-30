# styxrpc_named_open_srecord_until

[Русский](named_open_srecord_until.ru.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::launch`

```c
StyxRpcIoOutcome styxrpc_named_open_srecord_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);
```

Pass an attached `session`, absolute `path`, FIFO capacity 0–8 and writable `out` storage. Zero selects rendezvous. The optional `stop` hook borrows `state` until the call returns. The provider admits participants only when the capacity matches.

Success transfers one owned fid to `out`. Retire it with `styxrpc_vfs_close`. Failure or cancellation releases the temporary fid and leaves `out` unchanged. Use the usual named send and recv operations with whole S-records.
[Enrollment protocol](named_channel.md#buffered-enrollment) · [Example](../tests/flashvm/NAMED_BUFFER.md)
