# styxrpc_vfs_stream_close

[Русский](vfs_stream_close.ru.md) · [VFS streams](../VFS_STREAMS.md)

Include `<styxrpc/vfs_stream.h>` and link to `StyxRpc::launch`.

```c
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream);
```

Consume the caller's `stream` handle. `NULL` is harmless. Close returns
immediately. A multiplexed worker flushes the pending RPC before clunking
its fid. A sequential worker lets the active RPC finish under the transport
deadline, discards the reply and clunks its fid. The worker releases its own
session reference when cleanup completes. The handle expires on return.

[Header](../include/styxrpc/vfs_stream.h) · [Source](../src/vfs_stream.c)
