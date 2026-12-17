# styxrpc_vfs_stream_open

[Русский](vfs_stream_open.ru.md) · [VFS streams](../VFS_STREAMS.md)

Include `<styxrpc/vfs_stream.h>` and link to `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_open(struct StyxClient *session, const char *relative,
    size_t limit, StyxRpcVfsStream **out);
```

Admit one background open on a mounted multiplexed or sequential `session`. Borrow the
session and `relative` through the call. The path is relative to the attached
root and must pass ordinary VFS checks. `limit` is the maximum file size in
bytes and must be positive. For an empty file the worker confirms EOF on the opened fid. On `STYXRPC_STREAM_OK`, `out` receives an owned
stream handle. The worker retains the session and copied path.

Use `poll_size` to learn the result of the open and acquire its size. Call
`close` to retire the handle even if the open fails later. Invalid arguments
return `STYXRPC_STREAM_INVALID`. Allocation or worker admission failure returns
`STYXRPC_STREAM_NO_MEMORY`. Failures leave `out` unchanged. The caller does
not wait for protocol I/O or a vacant worker.

[Header](../include/styxrpc/vfs_stream.h) · [Source](../src/vfs_stream.c)
