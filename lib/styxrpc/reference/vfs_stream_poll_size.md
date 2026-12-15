# styxrpc_vfs_stream_poll_size

[Русский](vfs_stream_poll_size.ru.md) · [VFS streams](../VFS_STREAMS.md)

Include `<styxrpc/vfs_stream.h>` and link to `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_poll_size(StyxRpcVfsStream *stream, size_t *size);
```

Poll the borrowed `stream` from its owning thread. On
`STYXRPC_STREAM_OK`, write the positive advertised file size in bytes to
`size`. While the open is in flight, return `STYXRPC_STREAM_PENDING` and
leave `size` unchanged. Remote open failure returns
`STYXRPC_STREAM_NOT_FOUND`, metadata I/O failure returns
`STYXRPC_STREAM_ERROR`, and an invalid extent returns
`STYXRPC_STREAM_INVALID`. A terminal failure leaves `size` unchanged.
The polling call performs no protocol I/O.

[Header](../include/styxrpc/vfs_stream.h) · [Source](../src/vfs_stream.c)
