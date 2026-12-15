# styxrpc_vfs_stream_close

[Русский](vfs_stream_close.ru.md) · [VFS streams](../VFS_STREAMS.md)

Include `<styxrpc/vfs_stream.h>` and link to `StyxRpc::launch`.

```c
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream);
```

Consume the caller's `stream` handle. `NULL` is harmless. The pending
open or read is cancelled on the worker, which independently retires the
fid and its session reference. Close returns without waiting for the worker,
a flush reply or a clunk reply. Do not use the handle again after closing it.

[Header](../include/styxrpc/vfs_stream.h) · [Source](../src/vfs_stream.c)
