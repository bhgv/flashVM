# styxrpc_vfs_stream_read

[Русский](vfs_stream_read.ru.md) · [VFS streams](../VFS_STREAMS.md)

Include `<styxrpc/vfs_stream.h>` and link to `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_read(StyxRpcVfsStream *stream, size_t offset,
    void *bytes, size_t capacity, size_t *used);
```

Request or collect one read on the borrowed `stream` from its owning
thread. `offset` equals the count already delivered. `bytes` is writable
for `capacity` bytes during the call. The worker retains no view of it.
The next read request uses the lower of `capacity`, the remaining file size
and the open fid's effective I/O unit.

On `STYXRPC_STREAM_OK`, copy the confirmed bytes and set `used`. A zero
count means confirmed EOF. Poll at the same offset after
`STYXRPC_STREAM_PENDING`, using a buffer that can hold the requested reply.
A smaller buffer is allowed if the confirmed reply fits. A wrong offset,
invalid buffer or inadequate capacity returns `STYXRPC_STREAM_INVALID`.
Read transfer failure, early EOF and bytes beyond the advertised size yield
`STYXRPC_STREAM_ERROR`. Pending and failed calls leave outputs unchanged.
The polling call performs no protocol I/O.

[Header](../include/styxrpc/vfs_stream.h) · [Source](../src/vfs_stream.c)
